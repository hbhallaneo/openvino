// Copyright (C) 2018-2026 Intel Corporation
// SPDX-License-Identifier: Apache-2.0
//

#include "perf_data_selector.hpp"

#include <algorithm>
#include <cctype>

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

std::string DevicePerfData::normalize_cpuid(const std::string& cpuid) {
    std::string s = cpuid;
    const auto first = s.find_first_not_of(" \t\n\r");
    if (first == std::string::npos)
        return {};
    const auto last = s.find_last_not_of(" \t\n\r");
    s = s.substr(first, last - first + 1);
    // Strip surrounding quotes (IPF GetNode returns a JSON-encoded string, e.g. "c06c2").
    if (s.size() >= 2 && (s.front() == '"' || s.front() == '\'') && s.back() == s.front())
        s = s.substr(1, s.size() - 2);
    if (s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        s = s.substr(2);
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return s;
}

DevicePerfData DevicePerfData::parse(const std::string& json_str) {
	DevicePerfData result;
	if (json_str.empty())
		return result;
	try {
		const auto root = nlohmann::json::parse(json_str);
		if (!root.is_object())
			return DevicePerfData{};
		for (auto cpu_it = root.begin(); cpu_it != root.end(); ++cpu_it) {
			const auto cpuid = normalize_cpuid(cpu_it.key());
			if (cpuid.empty() || !cpu_it.value().is_object())
				continue;
			std::map<std::string, DevicePerfProfile> dev_profiles;
			for (auto dev_it = cpu_it.value().begin(); dev_it != cpu_it.value().end(); ++dev_it) {
				const auto& dev_json = dev_it.value();
				if (!dev_json.is_object())
					continue;
				DevicePerfProfile profile;
				if (dev_json.contains("AIL"))
					profile.ail = parse_curve(dev_json["AIL"]);
				if (dev_json.contains("TPT"))
					profile.tpt = parse_curve(dev_json["TPT"]);
				dev_profiles[dev_it.key()] = std::move(profile);
			}
			if (!dev_profiles.empty())
				result.m_profiles[cpuid] = std::move(dev_profiles);
		}
	} catch (...) {
		return DevicePerfData{};
	}
	return result;
}

const std::map<std::string, DevicePerfProfile>* DevicePerfData::profiles_for(const std::string& cpuid) const {
	const auto it = m_profiles.find(normalize_cpuid(cpuid));
	return it == m_profiles.end() ? nullptr : &it->second;
}

}  // namespace auto_plugin
}  // namespace ov