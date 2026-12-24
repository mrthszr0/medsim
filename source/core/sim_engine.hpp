#pragma once

#include "action_catalog.hpp"
#include "sim_models.hpp"

#include <string>

namespace medsim3ds {
namespace sim {

void start_case(const CaseBlueprint& bp, LiveSimState& st);
void add_chart(LiveSimState& st, const std::string& speaker, const std::string& text, Urgency u = Urgency::Info);

// Advances clinical time, delivers ready pending lab/imaging orders, and runs deterioration if unstabilized!
// Returns true if an alarm/deterioration event fired.
bool advance_time(const CaseBlueprint& bp, LiveSimState& st, int delta_min, bool difficulty_fast = false);

// Standard 8-Panel Actions (0 ms local execution, always consistent with CaseBlueprint!)
bool perform_stabilize(const CaseBlueprint& bp, LiveSimState& st, const std::string& action_id);
bool perform_exam(const CaseBlueprint& bp, LiveSimState& st, int sys_idx);
bool order_investigation(const CaseBlueprint& bp, LiveSimState& st, const std::string& inv_id);
bool perform_intervention(const CaseBlueprint& bp, LiveSimState& st, const std::string& action_id);
bool call_consult(const CaseBlueprint& bp, LiveSimState& st, const std::string& specialty_name);
void toggle_differential(LiveSimState& st, const std::string& dx_name);

// Applies an Open-World Gemini Clinical Arbiter JSON response directly into LiveSimState!
bool apply_ai_arbiter_json(const CaseBlueprint& bp, LiveSimState& st, const std::string& raw_json, std::string& out_err);

// Computes complete 5-axis Full Code OSCE Debriefing Report
void finalize_handoff(const CaseBlueprint& bp, LiveSimState& st, const std::string& chosen_dx, int chosen_dispo);

// Applies optional Gemini personalized debrief summary to an already-computed DebriefReport
bool apply_ai_debrief_json(LiveSimState& st, const std::string& raw_json);

} // namespace sim
} // namespace medsim3ds
