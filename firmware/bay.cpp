#include "bay.h"
#include "config.h"

// ----- Function Prototypes ----- //
static bool check_faults(Bay& b, const Inputs& in);
static bool check_faults_fixed(Bay& b, const Inputs& in);
static bool cell_expected(BayState s);
static void set_state(Bay& b, BayState next, uint32_t now_ms, FaultCode fault_code = FaultCode::None);
Outputs bay_step(Bay& b, const Inputs& in);

// ----- Expected Cell Function ----- //
static bool cell_expected(BayState s) {
  return s != BayState::Empty && s != BayState::Enabled;
}

// ----- Set State Function ----- //
static void set_state(Bay& b, BayState next, uint32_t now_ms, FaultCode fault_code = FaultCode::None) {
  if (b.state == next) return; // No state change if current state already matches desired state
  
  b.prev_state     = b.state;
  b.state          = next;
  b.state_since_ms = now_ms;

  if (next == BayState::Fault) {
    b.fault = fault_code;
  } else {
    b.fault = FaultCode::None;
  }
}

// ----- Periodic Fault Check Function ----- //
static bool check_faults(Bay& b, const Inputs& in) {
  // Over-voltage fault check
  if (in.voltage_mv > MV_OVERVOLTAGE_FAULT) {
    set_state(b, BayState::Fault, in.now_ms, FaultCode::Overvoltage);
    return true;
  }

  // Under-voltage fault check
  if (in.voltage_mv < MV_UNDERVOLTAGE_FAULT && cell_expected(b.state)) {
    set_state(b, BayState::Fault, in.now_ms, FaultCode::Undervoltage);
    return true;
  }

  // Over-temperature fault check
  if (in.temp_dc > DC_OVERTEMP_FAULT) {
    set_state(b, BayState::Fault, in.now_ms, FaultCode::Overtemperature);
    return true;
  }

  // Over-current fault check
  if (in.current_ma > MA_OVERCURRENT_FAULT) {
    set_state(b, BayState::Fault, in.now_ms, FaultCode::Overcurrent);
    return true;
  }

  // Internal resistance fault check
  if (in.voltage_mv / in.current_ma > MAX_INTERNAL_RESISTANCE) {
    set_state(b, BayState::Fault, in.now_ms, FaultCode::InternalResistance);
    return true;
  }

  // Unexpected cell removal check (resets bay to empty)
  if (in.voltage_mv < MV_PRESENT && cell_expected(b.state)) {
    set_state(b, BayState::Empty, in.now_ms);
  }

  return false;
}

// Check to see if faults are fixed, includes leeway from fault threshold so we use different constants compared to check_faults()
static bool faults_cleared(Bay& b, const Inputs& in) {
  if (in.voltage_mv >= MV_UNDERVOLTAGE_CLEAR &&
      in.voltage_mv <= MV_OVERVOLTAGE_CLEAR &&
      in.temp_dc <= DC_OVERTEMP_CLEAR &&
      in.current_ma <= MA_OVERCURRENT_CLEAR) {
     // TODO: Ensure internal resistance is false
    set_state(b, b.prev_state, in.now_ms);
    return true;
  }
}

void bay_init(Bay& b) {
  b.state = BayState::Empty;
  b.state_since_ms = 0;
  b.capacity_mah_x1000 = 0;
}

Outputs bay_step(Bay& b, const Inputs& in) {
  // Fault check at the start of each step
  if (check_faults(b, in)) {
    return Outputs{false, false};
  }

  switch (b.state) {
    case BayState::Empty:
      // TODO: Switch logic
      break;

    case BayState::Enabled:
      // TODO: Switch logic
      break;

    case BayState::Identifying:
      // TODO: Switch logic
      break;

    case BayState::Precheck:
      // TODO: Switch logic
      break;

    case BayState::Charge1:
      // Transition to discharging once fully charged
      if (in.voltage_mv >= MV_CUTOFF_CHARGING) {
        set_state(b, BayState::Discharge, in.now_ms);
        break;
      }

      // Otherwise, enable charging and disable discharging
      return Outputs{true, false};

    case BayState::Discharge:
      // Transition to Charge2 once fully discharged
      if (in.voltage_mv <= MV_CUTOFF_DISCHARGING) {
        set_state(b, BayState::Charge2, in.now_ms);
        break;
      }

      // Otherwise, disable charging and enable discharging
      return Outputs{false, true};

    case BayState::Charge2:
      // Transition to Complete once fully charged
      if (in.voltage_mv >= MV_CUTOFF_CHARGING) {
        set_state(b, BayState::Complete, in.now_ms);
        break;
      }

      // Otherwise, enable charging and disable discharging
      return Outputs{true, false};

    case BayState::Complete:
      // Transition to Empty once the cell is removed
      if (in.voltage_mv < MV_PRESENT) {
        set_state(b, BayState::Empty, in.now_ms);
        break;
      }
      
      // Otherwise, disable both charging and discharging
      return Outputs{false, false}; // Charge disabled, discharge disabled

    case BayState::Fault:
      // Transition to previous state if fault is cleared
      if (faults_cleared(b, in)) {
        set_state(b, b.prev_state, in.now_ms);
        break;
      }

      // Otherwise, disable both charging and discharging
      return Outputs{false, false};
  }

  return Outputs{false, false}; // Default to disabling both charging and discharging if no state matches

  // Outputs: Enable/disable charging/discharging based on the current state
  Outputs out{false, false};
  
  if (b.state == BayState::Charge1 || b.state == BayState::Charge2) {
    out.charge_en = true;
    // No charging current required, set by sense resistor in charging circuit
  } 
  
  else if (b.state == BayState::Discharge) {
    out.discharge_en = true;
    out.discharge_ma = DISCHARGE_MA;
  }
  return out;
}