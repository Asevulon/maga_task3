#pragma once

#include "config.h"
#include "caf.h"
#include "noise/noise.h"

void test_scenario(const Config &conf)
{
    uint64_t threads = conf["Параметры исследования устойчивости алгоритма"]["Потоки"];

    std::cout << YELLOW << "Эксперимент начат" << RESET << std::endl;

    SourceParams sp = conf;
    auto mod = create_modulation(sp);
    auto mod_n = apply_white_noise(mod, sp);
    auto mod_keys = modulation_keys(sp);

    auto doppler = create_doppler(sp, mod);
    auto doppler_n = apply_white_noise(doppler, sp);
    auto doppler_keys = create_doppler_keys(sp);

    auto res = vfn(
        mod_n, doppler_n, threads);

    auto parsed = parse_vfn(res, sp.fs);

    double dt_max = 1. / sp.fs;
    double df_max = sp.fs / (res.front().size() - 1);

    double dt = fabs(parsed.first - sp.delay);
    double df = fabs(parsed.second - sp.shift);

    std::string color = (dt < dt_max) ? GREEN : RED;
    std::cout << color << "Задержка: " << parsed.first * 1000 << "мс" << RESET << std::endl;
    std::cout << "Доверительный интервал: " << dt_max * 1000 << "мс" << std::endl;

    color = (df < df_max) ? GREEN : RED;
    std::cout << color << "Доплер: " << parsed.second << "Гц" << RESET << std::endl;
    std::cout << "Доверительный интервал: " << df_max << "Гц" << std::endl;

    std::cout << YELLOW << "Эксперимент завершен" << RESET << std::endl;

    // графики
    auto mod_n_l = line("Сигнал", mod_keys, mod_n);
    auto doppler_n_l = line("Сигнал", doppler_keys, doppler_n);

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

    GnuplotMultiParams multiplot;
    multiplot.name = "Определение сдвига и Доплеровского смещения";
    multiplot.plots = {
        plot_b,
        plot_doppler,
    };

    if (w.single_window)
        for (auto &p : multiplot.plots)
            draw_plot(p);
    else
        draw_plot(multiplot);

    auto x_keys = autokeys(res);
    for (auto &x : x_keys)
        x /= sp.fs;

    auto f_keys = autokeys(res.front());
    for (auto &f : f_keys)
    {
        f = sp.fs * f / (f_keys.size() - 1);
        f -= sp.fs / 2.;
    }

    for (auto &line : res)
    {
        auto half = line.size() / 2;
        std::rotate(line.begin(), line.begin() + half, line.end());
    }

    std::ofstream plot3d("data/data.txt");
    for (size_t i = 0; i < x_keys.size(); ++i)
    {
        for (size_t j = 0; j < res[i].size(); ++j)
        {
            plot3d << f_keys[j] << " " << x_keys[i] << " " << res[i][j] << std::endl;
        }
        plot3d << std::endl;
    }
    plot3d.close();

    auto gp_res = system("gnuplot -p plot3d.gp");
}