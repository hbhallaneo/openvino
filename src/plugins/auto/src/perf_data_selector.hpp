// Copyright (C) 2018-2026 Intel Corporation
// SPDX-License-Identifier: Apache-2.0
//

#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace ov {
namespace auto_plugin {

// A single AIL curve: (utilization%, latency) samples sorted by utilization.
struct PerfCurve {
    std::vector<std::pair<float, float>> samples;
    bool empty() const {
        return samples.empty();
    }

    // Linear interpolation; clamps to the endpoints outside the sampled range.
    float interpolate(float utilization) const;
};

// Parsed DEVICE_PERF_DATA: device type ("CPU"/"GPU"/"NPU") -> AIL curve.
class DevicePerfData {
public:
    DevicePerfData() = default;

    // Parses the DEVICE_PERF_DATA JSON string. Returns empty data on any error.
    static DevicePerfData parse(const std::string& json_str);

    bool empty() const {
        return m_profiles.empty();
    }

    // Number of device-type AIL profiles parsed (for diagnostics).
    std::size_t size() const {
        return m_profiles.size();
    }

    // Returns nullptr when the device type has no AIL curve.
    const PerfCurve* curve_for(const std::string& device_type) const;

private:
    std::map<std::string, PerfCurve> m_profiles;
};

}  // namespace auto_plugin
}  // namespace ov