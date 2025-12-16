#pragma once

#include "modulation.h"
#include "scheduler.h"

std::vector<std::vector<double>> vfn(
    const modulation_t &mod,
    const modulation_t &dop,
    const uint64_t &threads)
{
    Scheduler task_pull;
    task_pull.set_max_thread_num(threads);

    size_t shifts = mod.size() - dop.size() + 1;
    std::vector<std::vector<double>> res(shifts);

    for (size_t i = 0; i < shifts; ++i)
    {
        task_pull.start(
            [mod, dop, i,
             &res]()
            {
                modulation_t mod_ext = mod;
                modulation_t dop_ext(mod.size());
                std::copy(dop.begin(), dop.end(), dop_ext.begin() + i);

                for (size_t j = 0; j < mod.size(); ++j)
                    mod_ext[j] = conj(mod_ext[j]) * dop_ext[j];

                mod_ext.resize(next_power_of_two(mod_ext.size()));
                fourea(mod_ext, -1);
                res[i] = abs(mod_ext);
            });
    }

    task_pull.stop();

    return res;
}

std::pair<double, double> parse_vfn(const std::vector<std::vector<double>> &res, double fs)
{
    size_t idt = 0;
    size_t idf = 0;

    for (size_t i = 0; i < res.size(); ++i)
    {
        for (size_t j = 0; j < res[i].size(); ++j)
        {
            if (res[i][j] > res[idt][idf])
            {
                idt = i;
                idf = j;
            }
        }
    }

    double t = idt / fs;
    double f = fs * double(idf) / double(res.front().size());

    return {t, f};
}