/* AW-01 - AutoWah JUCE based audio plugin
   Copyright (C) 2026 Erwan Gateau-Magdeleine

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include <catch2/catch_all.hpp>
#include "WahFilter.h"
#include "kissFFTUtility.h"

using namespace Catch;

/* FFT parameters */
constexpr int IR_LENGTH = 1024;
constexpr double SAMPLE_RATE = 48000.0;
constexpr float FREQ_CUTOFF = 1000.0f;
constexpr float Q = 0.707f;

TEST_CASE("Test WahFilter", "[wahFilter]")
{
    /* Generate an impulse */
    std::vector<float> impulse(IR_LENGTH, 0);
    impulse[0] = 1.0f;

    /* Create response */
    std::vector<float> response(IR_LENGTH);

    /* Create magnitude vector*/
    std::vector<float> magnitude;

    SECTION("Low-pass filter functions properly")
    {
        WahFilter<float> lpf;
        lpf.setCenterFrequency(FREQ_CUTOFF);
        lpf.setResonance(Q);
        lpf.setFilterType(LPF);
        lpf.prepare(SAMPLE_RATE);

        /* Process the signal using temp as the process is in place */
        for (int i = 0; i < IR_LENGTH; i++)
        {
            response[i] = lpf.process(impulse[i]);
        }

        getFFTResponseFromSignal(response, magnitude);

        float magDC = magnitude[0];
        float magCutOff = getMagnitudeAtFrequency(magnitude, FREQ_CUTOFF, SAMPLE_RATE, IR_LENGTH);
        float magNyquist = magnitude[IR_LENGTH / 2];

        REQUIRE(magDC > 0.9f);
        REQUIRE(magNyquist < 0.1f);
        REQUIRE(magCutOff > magNyquist);
    }

    SECTION("Band-Pass filter functions properly")
    {
        WahFilter<float> bpf;
        bpf.setCenterFrequency(FREQ_CUTOFF);
        bpf.setResonance(Q);
        bpf.setFilterType(BPF);
        bpf.prepare(SAMPLE_RATE);

        /* Process the signal using temp as the process is in place */
        for (int i = 0; i < IR_LENGTH; i++)
        {
            response[i] = bpf.process(impulse[i]);
        }

        getFFTResponseFromSignal(response, magnitude);

        float magDC = magnitude[0];
        float magCutOff = getMagnitudeAtFrequency(magnitude, FREQ_CUTOFF, SAMPLE_RATE, IR_LENGTH);
        float magNyquist = magnitude[IR_LENGTH / 2];

        REQUIRE(magCutOff > magDC);
        REQUIRE(magCutOff > magNyquist);
        REQUIRE(magCutOff > 0.9);
    }

    SECTION("High-Pass filter functions properly")
    {
        WahFilter<float> hpf;
        hpf.setCenterFrequency(FREQ_CUTOFF);
        hpf.setResonance(Q);
        hpf.prepare(SAMPLE_RATE);
        hpf.setFilterType(HPF);

        /* Process the signal using temp as the process is in place */
        for (int i = 0; i < IR_LENGTH; i++)
        {
            response[i] = hpf.process(impulse[i]);
        }

        getFFTResponseFromSignal(response, magnitude);

        float magDC = magnitude[0];
        float magCutOff = getMagnitudeAtFrequency(magnitude, FREQ_CUTOFF, SAMPLE_RATE, IR_LENGTH);
        float magNyquist = magnitude[IR_LENGTH / 2];

        REQUIRE(magDC < 0.1);
        REQUIRE(magNyquist > 0.9);
        REQUIRE(magCutOff > magDC);
    }
}

TEST_CASE("Band Pass Magnitude", "[wahfilter]")
{
    WahFilter<float> filter;
    filter.setCenterFrequency(FREQ_CUTOFF);
    filter.setResonance(Q);
    filter.setFilterType(BPF);
    filter.prepare(SAMPLE_RATE);

    /* Call process once so coefficients are updated */
    filter.process(0.0f);

    SECTION("DC blocked")
    {
        auto mag = filter.getMagnitudeFromFrequency(0.0f);
        REQUIRE(mag == Approx(0.0f).margin(0.001f));
    }

    SECTION("Center Freq at 0dB")
    {
        auto mag = filter.getMagnitudeFromFrequency(FREQ_CUTOFF);
        REQUIRE(mag == Approx(1.0f).margin(0.001f));
    }

}

TEST_CASE("Magnitude updates when parameters change without processing audio", "[wahfilter]")
{
    WahFilter<float> filter;
    filter.prepare(SAMPLE_RATE);
    filter.setFilterParameters(FREQ_CUTOFF, Q, LPF);

    const auto originalMagnitude = filter.getMagnitudeFromFrequency(FREQ_CUTOFF);

    filter.setCenterFrequency(2.0f * FREQ_CUTOFF);
    const auto changedCutoffMagnitude = filter.getMagnitudeFromFrequency(FREQ_CUTOFF);
    REQUIRE(changedCutoffMagnitude > originalMagnitude);

    filter.setResonance(5.0f);
    const auto changedResonanceMagnitude = filter.getMagnitudeFromFrequency(FREQ_CUTOFF);
    REQUIRE(changedResonanceMagnitude != Approx(changedCutoffMagnitude).margin(0.01f));

    filter.setFilterType(HPF);
    const auto changedTypeMagnitude = filter.getMagnitudeFromFrequency(FREQ_CUTOFF);
    REQUIRE(changedTypeMagnitude != Approx(changedResonanceMagnitude).margin(0.01f));
}

TEST_CASE("Low Pass Magnitude", "[wahfilter]")
{
    WahFilter<float> filter;
    filter.setCenterFrequency(FREQ_CUTOFF);
    filter.setResonance(Q);
    filter.setFilterType(LPF);
    filter.prepare(SAMPLE_RATE);

    /* Call process once so coefficients are updated */
    filter.process(0.0f);

    SECTION("DC is fully passed")
    {
        auto mag = filter.getMagnitudeFromFrequency(0.0f);
        REQUIRE(mag == Approx(1.0f).margin(0.001f));
    }

    SECTION("Cutoff is at -3dB")
    {
        auto mag = filter.getMagnitudeFromFrequency(FREQ_CUTOFF);
        REQUIRE(mag == Approx(0.707f).margin(0.001f));
    }

    SECTION("One octave above cutoff is attenuated ~-12dB")
    {
        auto mag = filter.getMagnitudeFromFrequency(2.0f * FREQ_CUTOFF);
        REQUIRE(mag == Approx(0.25f).margin(0.01f));
    }

    SECTION("Nyquist is fully blocked")
    {
        auto mag = filter.getMagnitudeFromFrequency(SAMPLE_RATE / 2.0f);
        REQUIRE(mag == Approx(0.0f).margin(0.001f));
    }
}

TEST_CASE("High Pass Magnitude", "[wahfilter]")
{
    WahFilter<float> filter;
    filter.setCenterFrequency(FREQ_CUTOFF);
    filter.setResonance(Q);
    filter.setFilterType(HPF);
    filter.prepare(SAMPLE_RATE);

    /* Call process once so coefficients are updated */
    filter.process(0.0f);

    SECTION("DC is fully blocked")
    {
        auto mag = filter.getMagnitudeFromFrequency(0.0f);
        REQUIRE(mag == Approx(0.0f).margin(0.001f));
    }

    SECTION("Cutoff is at -3dB")
    {
        auto mag = filter.getMagnitudeFromFrequency(FREQ_CUTOFF);
        REQUIRE(mag == Approx(0.707f).margin(0.001f));
    }

    SECTION("One octave above cutoff is attenuated ~-12dB")
    {
        auto mag = filter.getMagnitudeFromFrequency(FREQ_CUTOFF / 2.0f);
        REQUIRE(mag == Approx(0.25f).margin(0.01f));
    }

    SECTION("Nyquist is fully passed")
    {
        auto mag = filter.getMagnitudeFromFrequency(SAMPLE_RATE / 2);
        REQUIRE(mag == Approx(1.0f).margin(0.001f));
    }
}
