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
// TODO: Why do we need to return a value?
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
  if (in.temp_dc > TEMP_STOP_DC) {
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
  if (in.voltage_mv < V_PRESENT_MV && cell_expected(b.state)) {
    set_state(b, BayState::Empty, in.now_ms);
  }

  return false;
}

// Check to see if faults are fixed (includes leeway from fault threshold)
static bool check_faults_fixed(Bay& b, const Inputs& in) {
  // Ensure over-voltage is false
  if (in.voltage_mv >= MV_CUTOFF_DISCHARGING &&
      in.voltage_mv <= MV_CUTOFF_CHARGING &&
      in.temp_dc <= TEMP_CONTINUE_DC &&
      in.current_ma <= MA_DISCHARGING) {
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
  if (check_faults(b, in)) {
    return Outputs{false, false};
  } // TODO: Verify this check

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
      if (in.voltage_mv < V_PRESENT_MV) {
        set_state(b, BayState::Empty, in.now_ms);
        break;
      }
      
      // Otherwise, disable both charging and discharging
      return Outputs{false, false}; // Charge disabled, discharge disabled

    case BayState::Fault:
      // Before entering this state, we need to store the previous state so we can return to it after the fault is cleared.
      // Run check_faults(), if it returns false then return to the previous state. If it returns true, stay in Fault.
      // Need different case for each fault type.
      // TODO: We also need to make sure it doesn't leave fault until the values are well below the safe threshold (listed in config.h)
      break;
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