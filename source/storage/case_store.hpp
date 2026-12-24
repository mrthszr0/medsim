#pragma once

#include "../core/sim_models.hpp"

#include <string>
#include <vector>

namespace medsim3ds {
namespace storage {

inline constexpr const char* kDefaultRoot = "sdmc:/3ds/MedSim3DS";

void ensure_directories(const std::string& root_dir);
bool atomic_write_text(const std::string& path, const std::string& content);

// Config & Stats
bool save_all(const AppConfig& cfg, const UserStats& stats, const std::string& root_dir);
bool load_all(AppConfig& cfg, UserStats& stats, const std::string& root_dir);

// Secure API Key (stored ONLY in local SD file api_key.txt, never in repo!)
std::string load_api_key(const std::string& root_dir);
bool save_api_key(const std::string& key, const std::string& root_dir);

// Permanent AI-Generated CaseBlueprint Library (cases/ai_XXXX.json)
bool parse_case_blueprint_json(const std::string& raw_json, CaseBlueprint& out, std::string& err_msg);
std::string serialize_case_blueprint_json(const CaseBlueprint& bp);

// Saves new AI case permanently to root_dir/cases/ai_XXXX.json and assigns its sequential ID!
bool save_ai_case(CaseBlueprint& bp, const std::string& root_dir);

// Loads all valid permanent AI cases from root_dir/cases/ (tolerates & skips corrupted files!)
std::vector<CaseBlueprint> load_all_ai_cases(const std::string& root_dir);

} // namespace storage
} // namespace medsim3ds
