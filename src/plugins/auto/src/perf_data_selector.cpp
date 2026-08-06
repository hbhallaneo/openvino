// Copyright (C) 2018-2026 Intel Corporation
// SPDX-License-Identifier: Apache-2.0
//

#include "perf_data_selector.hpp"

#include <algorithm>

#include "nlohmann/json.hpp"

namespace ov {
namespace auto_plugin {

namespace {
PerfCurve parse_curve(const nlohmann::json& arr) {
    PerfCurve curve;
    if (!arr.is_array())
        return curve;
    for (const auto& point : arr) {
        if (point.is_array() && point.size() == 2 && point[0].is_number() && point[1].is_number()) {
            curve.samples.emplace_back(point[0].get<float>(), point[1].get<float>());
        }
    }
    std::sort(curve.samples.begin(), curve.samples.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });
    return curve;
}
}  // namespace

float PerfCurve::interpolate(float utilization) const {
    if (samples.empty())
        return 0.0f;
    if (utilization <= samples.front().first)
        return samples.front().second;
    if (utilization >= samples.back().first)
        return samples.back().second;
    for (size_t i = 1; i < samples.size(); ++i) {
        if (utilization <= samples[i].first) {
            const auto& a = samples[i - 1];
            const auto& b = samples[i];
            const float span = b.first - a.first;
            if (span <= 0.0f)
                return a.second;
            const float ratio = (utilization - a.first) / span;
            return a.second + ratio * (b.second - a.second);
        }
    }
    return samples.back().second;
}

DevicePerfData DevicePerfData::parse(const std::string& json_str) {
    DevicePerfData result;
    if (json_str.empty())
        return result;
    try {
        const auto root = nlohmann::json::parse(json_str);
        if (!root.is_object())
            return DevicePerfData{};
        // Schema: { "CPU": { "AIL": [[util, latency], ...] }, "GPU": {...}, "NPU": {...} }
        for (auto dev_it = root.begin(); dev_it != root.end(); ++dev_it) {
            const auto& dev_json = dev_it.value();
            if (!dev_json.is_object() || !dev_json.contains("AIL"))
                continue;
            PerfCurve ail = parse_curve(dev_json["AIL"]);
            if (!ail.empty())
                result.m_profiles[dev_it.key()] = std::move(ail);
        }
    } catch (...) {
        return DevicePerfData{};
    }
    return result;
}

const PerfCurve* DevicePerfData::curve_for(const std::string& device_type) const {
    const auto it = m_profiles.find(device_type);
    return it == m_profiles.end() ? nullptr : &it->second;
}

}  // namespace auto_plugin
}  // namespace ov