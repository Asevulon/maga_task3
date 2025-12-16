#pragma once

#include <vector>
#include <string>
#include <functional>

#include "cmplx/cmplx.h"
#include "config.h"
#include "general/general.h"
#include "general/const.h"
#include "bitseq.h"

class SourceParams
{
protected:
    void parse_params(const Config &c)
    {
        auto s = c["Параметры сигналов"];

        string mts = s["Тип модуляции"];
        if (mts == "bpsk")
            mt = bpsk;
        else if (mts == "bfsk")
            mt = bfsk;
        else if (mts == "ask2")
            mt = ask2;
        else
            throw std::runtime_error("unknown modulation mode: " + mts);

        fs = 1000. * s["Частота дискретизации, кГц"].get<double>();
        bitnum = s["Число бит"];
        tb = s["Скорость передачи данных, бит/с"];
        snr = s["Отношение сигнал/шум, дБ"];

        delay = 1e-3 * s["Задержка в исследуемом сигнале, мс"].get<double>();
        length = 1e-3 * s["Длительность исследуемого сигнала, мс"].get<double>();

        shift = s["Доплеровское смещение, Гц"];

        auto ask2_p = s["Параметры ask2"];
        A1 = ask2_p["Амплитуда при 1"];
        A0 = ask2_p["Амплитуда при 0"];
    }

public:
    using string = std::string;

    enum ModulationType
    {
        bpsk,
        bfsk,
        ask2,
        unknown
    };

    SourceParams() {}
    SourceParams(const Config &c)
    {
        parse_params(c);
        auto rnd = create_random(1);
        bits = random_bits(rnd.front(), bitnum);
    }
    SourceParams(const Config &c, std::mt19937 &rnd)
    {
        parse_params(c);
        bits = random_bits(rnd, bitnum);
    }

    ModulationType mt = unknown;
    double fs = 0;
    uint64_t bitnum = 0;
    double tb = 0;
    double delay = 0;
    double length = 0;
    double snr = 0;
    double shift = 0;
    double phase0 = 0;
    bitseq bits;
    double A1 = 0;
    double A0 = 0;
};

typedef std::vector<cmplx> modulation_t;
typedef std::function<modulation_t &(const SourceParams &, const size_t &, modulation_t &)> apply_modulation_t;

static modulation_t &apply_modulation_base(
    const SourceParams &p,
    const apply_modulation_t &impl,
    modulation_t &res)
{
    double size_per_bit = p.fs / p.tb;
    size_t size = p.bitnum * size_per_bit;

    if (res.size() < size)
        res.resize(size);

    impl(p, (size_t)size_per_bit, res);

    if (res.size() > size)
        for (size_t i{size}; i < res.size(); ++i)
            res[i] = cmplx{};

    return res;
}

static modulation_t &apply_modulation_bpsk_impl(
    const SourceParams &p,
    const size_t &spb,
    modulation_t &res)
{
    for (size_t j = 0; j < p.bits.size(); ++j)
    {
        cmplx mod_val(p.bits[j] ? 1 : -1, 0);
        size_t offset = j * spb;
        for (size_t i = 0; i < spb; ++i)
            res[offset + i] = mod_val;
    }
    return res;
}

static modulation_t &apply_modulation_bfsk_impl(
    const SourceParams &p,
    const size_t &spb,
    modulation_t &res)
{
    double df = p.tb / 2.;
    double df1 = df / p.fs;
    double df0 = -df1;
    double phase = 0;
    for (size_t j = 0; j < p.bits.size(); ++j)
    {
        double df_cur = p.bits[j] ? df1 : df0;
        size_t offset = j * spb;
        for (size_t i = 0; i < spb; ++i)
        {
            if (phase > Pi2)
                phase -= Pi2;
            res[offset + i] = cmplx(cos(phase), sin(phase));
            phase += df_cur;
        }
    }
    return res;
}

static modulation_t &apply_modulation_ask2_impl(
    const SourceParams &p,
    const size_t &spb,
    modulation_t &res)
{
    for (size_t j = 0; j < p.bits.size(); ++j)
    {
        cmplx mod_val(p.bits[j] ? p.A1 : p.A0, 0);
        size_t offset = j * spb;
        for (size_t i = 0; i < spb; ++i)
            res[offset + i] = mod_val;
    }
    return res;
}

inline modulation_t &apply_bpsk(const SourceParams &p, modulation_t &res)
{
    return apply_modulation_base(p, apply_modulation_bpsk_impl, res);
}
inline modulation_t &apply_bfsk(const SourceParams &p, modulation_t &res)
{
    return apply_modulation_base(p, apply_modulation_bfsk_impl, res);
}
inline modulation_t &apply_ask2(const SourceParams &p, modulation_t &res)
{
    return apply_modulation_base(p, apply_modulation_ask2_impl, res);
}

inline modulation_t &apply_modulation(const SourceParams &p, modulation_t &res)
{
    switch (p.mt)
    {
    case SourceParams::bpsk:
        apply_bpsk(p, res);
        break;

    case SourceParams::bfsk:
        apply_bfsk(p, res);
        break;

    case SourceParams::ask2:
        apply_ask2(p, res);
        break;

    default:
        throw std::runtime_error("unknown modulation mode");
        break;
    }
    return res;
}

inline modulation_t create_modulation(const SourceParams &p)
{
    modulation_t res(p.bitnum * p.fs / p.tb);
    return apply_modulation(p, res);
}

static modulation_t &apply_doppler(const SourceParams &p, modulation_t &src, modulation_t &res)
{
    size_t beg = p.delay * p.fs;
    size_t end = beg + p.length * p.fs;

    double phase = 0;
    double df = Pi2 * p.shift / p.fs;

    for (size_t i = beg; i < end; ++i)
    {
        res[i - beg] = src[i] * cmplx{cos(phase), sin(phase)};
        phase += df;
        if (phase > Pi2)
            phase -= Pi2;
    }
    return res;
}

inline modulation_t create_doppler(const SourceParams &p, modulation_t &src)
{
    modulation_t res(p.length * p.fs);
    return apply_doppler(p, src, res);
}

inline std::vector<double> modulation_keys(const SourceParams &p)
{
    size_t src_size = p.bitnum * (p.fs / p.tb);
    std::vector<double> res;
    res.reserve(src_size);
    for (size_t i = 0; i < src_size; ++i)
        res.emplace_back(i / p.fs);
    return res;
}
inline std::vector<double> create_doppler_keys(const SourceParams &p)
{
    size_t beg = p.delay * p.fs;
    size_t end = beg + p.length * p.fs;
    std::vector<double> res;
    res.reserve(end - beg);
    for (size_t i = beg; i < end; ++i)
        res.emplace_back(p.delay + i / p.fs);
    return res;
}