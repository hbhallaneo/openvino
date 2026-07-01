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

// A single AIL or TPT curve: (utilization%, metric value) samples sorted by utilization.
struct PerfCurve {
	std::vector<std::pair<float, float>> samples;
	bool empty() const {
		return samples.empty();
	}

	// Linear interpolation; clamps to the endpoints outside the sampled range.
	float interpolate(float utilization) const;
};

struct DevicePerfProfile {
	PerfCurve ail;  // Average Inference Latency (lower is better)
	PerfCurve tpt;  // Throughput (higher is better)
};

// Parsed DEVICE_PERF_DATA: normalized CPUID -> (device type "CPU"/"GPU"/"NPU" -> profile).
class DevicePerfData {
public:
	DevicePerfData() = default;

	// Parses the DEVICE_PERF_DATA JSON string. Returns empty data on any error.
	static DevicePerfData parse(const std::string& json_str);

	// Canonical comparison form: trimmed, 0x-stripped, upper-cased hex.
	static std::string normalize_cpuid(const std::string& cpuid);

	bool empty() const {
		return m_profiles.empty();
	}

    // Number of distinct CPUID profiles parsed (for diagnostics).
    std::size_t size() const {
        return m_profiles.size();
    }

	// Returns nullptr when the CPUID is not present.
	const std::map<std::string, DevicePerfProfile>* profiles_for(const std::string& cpuid) const;

private:
	std::map<std::string, std::map<std::string, DevicePerfProfile>> m_profiles;
};

}  // namespace auto_plugin
}  // namespace ov