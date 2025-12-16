#pragma once

#include <string>

#include "modulation.h"
#include "noise/noise.h"
#include "plot/plot_line.h"
#include "scheduler.h"
#include "general/colors.h"

class ExperimentParams
{
public:
    ExperimentParams() {}
    ExperimentParams(const Config &c)
    {
        auto e = c["Параметры исследования устойчивости алгоритма"];

        shift_min = e["Начальное смещение"];
        shift_max = e["Конечное смещение"];
        steps = e["Количество шагов"];
        exp_num = e["Количество экспериментов"];
        threads = e["Потоки"];
    }

    double shift_min = 0;
    double shift_max = 0;
    uint64_t steps = 0;
    uint64_t exp_num = 0;
    uint64_t threads = 0;
};

inline auto find_shift_id(std::vector<double> &src)
{
    size_t id = 0;
    for (size_t i = 1; i < src.size(); ++i)
    {
        if (src[i] > src[id])
        {
            id = i;
        }
    }
    return id;
}
inline double convert_shift_id(const SourceParams &p, uint64_t id)
{
    return id / p.fs;
}

inline double estimation(const std::vector<double> &src)
{
    auto max = *std::max_element(src.begin(), src.end());

    double avg = 0;
    for (auto &x : src)
        avg += x;
    avg /= src.size();

    double sigma = 0;
    for (auto &x : src)
        sigma += (x - avg) * (x - avg);
    sigma /= src.size();

    return max / sqrt(sigma);
}

double single_exp(
    const Config &conf,
    std::mt19937 &rnd,
    const double &shift)
{
    SourceParams sp(conf, rnd);
    sp.shift = shift;

    auto mod = create_modulation(sp);
    auto doppler = create_doppler(sp, mod);

    apply_white_noise_raw(mod, 10, mod.size());
    apply_white_noise_raw(doppler, sp.snr, doppler.size());

    auto ext_size = std::max(mod.size(), doppler.size());
    ext_size = next_power_of_two(ext_size);

    zero_extention(mod, ext_size);
    zero_extention(doppler, ext_size);

    modulation_t r(ext_size);

    correlation_fft(mod, doppler, r);

    auto rabs = abs(r);

    return estimation(rabs);
}

double multiexp(
    const Config &conf,
    const ExperimentParams &ep,
    std::mt19937 &rnd,
    const double &shift)
{
    double est = 0;
    for (size_t i = 0; i < ep.exp_num; ++i)
    {
        est += single_exp(conf, rnd, shift);
    }
    return est / ep.exp_num;
}

std::vector<double> modulation_exp(const std::string &mod, Config conf)
{
    conf["Параметры сигналов"]["Тип модуляции"] = mod;

    ExperimentParams ep = conf;

    Scheduler scheduler;
    scheduler.set_max_thread_num(ep.threads);

    std::vector<double> res(ep.steps);

    auto rnd = create_random(ep.threads);

    double shift_step = (ep.shift_max - ep.shift_min) / (ep.steps - 1);

    for (size_t i = 0; i < ep.steps; ++i)
    {
        double cur_shift = ep.shift_min + shift_step * i;

        scheduler.start(
            [&res,
             i,
             &conf,
             &ep,
             &rnd,
             cur_shift]()
            {
                res[i] = multiexp(
                    conf,
                    ep,
                    rnd[i % ep.threads],
                    cur_shift);
            });
    }

    std::cout << YELLOW << "Начато исследование устойчивости алгоритма для " + mod << RESET << std::endl;

    while (scheduler.get_done_task_counter() < ep.steps)
    {
        std::cout << "Прогресс " << (float)scheduler.get_done_task_counter() / (float)ep.steps * 100 << "%\r" << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    std::cout << GREEN << "Завершено!" << RESET << std::endl;

    scheduler.stop();

    return res;
}

void exp_scenario(const Config &conf)
{
    SourceParams sp = conf;
    auto mod = create_modulation(sp);
    auto mod_n = apply_white_noise(mod, sp);
    auto mod_keys = modulation_keys(sp);

    auto doppler = create_doppler(sp, mod);
    auto doppler_n = apply_white_noise(doppler, sp);
    auto doppler_keys = create_doppler_keys(sp);

    auto mod_b = mod;
    auto dop_b = doppler;
    auto size = next_power_of_two(mod_b.size());
    zero_extention(mod_b, size);
    zero_extention(dop_b, size);
    modulation_t corr_c(size);
    correlation_fft(mod_b, dop_b, corr_c);
    auto corr = abs(corr_c);

    auto bpsk_res = modulation_exp("bpsk", conf);
    auto bfsk_res = modulation_exp("bfsk", conf);
    auto ask2_res = modulation_exp("ask2", conf);

    // std::vector<double> bpsk_res;
    // std::vector<double> bfsk_res;
    // std::vector<double> ask2_res;

    ExperimentParams ep = conf;
    double shift_step = (ep.shift_max - ep.shift_min) / (ep.steps - 1);
    std::vector<double> res_keys;
    for (size_t i = 0; i < ep.steps; ++i)
        res_keys.emplace_back(ep.shift_min + shift_step * i);

    // графики
    auto mod_n_l = line("Сигнал", mod_keys, mod_n);
    auto doppler_n_l = line("Сигнал", doppler_keys, doppler_n);
    auto corr_l = line("Корреляция", mod_keys, corr);

    auto bpsk_l = line("bpsk", res_keys, bpsk_res);
    auto bfsk_l = line("bfsk", res_keys, bfsk_res);
    auto ask2_l = line("ask2", res_keys, ask2_res);

    WindowParams w = conf;

    GnuplotParams plot;
    plot.gui_mode = w.windowing;
    plot.width = w.width;
    plot.height = w.height;

    auto plot_b = plot;
    plot_b.title = "Исходный сигнал";
    plot_b.x_label = "Время, с";
    plot_b.y_label = "Амплитуда";
    plot_b.lines = {mod_n_l};

    auto plot_doppler = plot;
    plot_doppler.title = "С Допплеровским смещением";
    plot_doppler.x_label = "Время, с";
    plot_doppler.y_label = "Амплитуда";
    plot_doppler.lines = {doppler_n_l};

    auto plot_corr = plot;
    plot_corr.title = "Корреляция";
    plot_corr.x_label = "Время, с";
    plot_corr.y_label = "Корреляция";
    plot_corr.lines = {corr_l};

    auto plot_exp = plot;
    plot_exp.title = "Исследование устойчивости алгоритма";
    plot_exp.x_label = "Доплеровский сдвиг, Гц";
    plot_exp.y_label = "Оценка";
    plot_exp.lines = {
        bpsk_l,
        bfsk_l,
        ask2_l,
    };

    GnuplotMultiParams multiplot;
    multiplot.name = "Исследование устойчивости алгоритма";
    multiplot.plots = {
        plot_b,
        plot_doppler,
        plot_corr,
        plot_exp};

    if (w.single_window)
        for (auto &p : multiplot.plots)
            draw_plot(p);
    else
        draw_plot(multiplot);
}