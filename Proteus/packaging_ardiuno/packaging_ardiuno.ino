// ============================================================
//  BISCUIT PACKING SYSTEM — PROTEUS SIMULATION v3
//  Arduino MEGA 2560
//
//  FIXES in this version vs previous:
//  [1] Replaced Arduino Stepper library with manual step()
//      function — library has RPM timing bugs on MEGA 2560
//      and leaves coil states that confuse Proteus
//  [2] DC motor ENA driven with digitalWrite(HIGH) not
//      analogWrite() — Proteus L298N model is digital-only
//      and does not respond to PWM on ENA
//  [3] Added PHASE_GAP delay between every phase so Proteus
//      can fully flush its event queue before the next motor starts
//  [4] Stepper sequence: H-step → H-step → ... uses a manual
//      4-step full-step sequence table, giving Proteus
//      clean, predictable coil transitions
//
//  SIM values = what you compile for Proteus
//  HW  values = what you swap in for real hardware
// ============================================================

// ── PIN DEFINITIONS ─────────────────────────────────────────

// Stepper H — Horizontal (Port A: D22–D25)
#define H_IN1  22
#define H_IN2  23
#define H_IN3  24
#define H_IN4  25

// Stepper V — Vertical (Port C: D30–D33)
#define V_IN1  30
#define V_IN2  31
#define V_IN3  32
#define V_IN4  33

// Stepper R — Rotational (Port L: D42–D45)
#define R_IN1  42
#define R_IN2  43
#define R_IN3  44
#define R_IN4  45

// DC Motor — L298N (Port H: D6–D8)
#define DC_ENA  6    // FIX: driven HIGH/LOW — NOT analogWrite in Proteus
#define DC_IN1  7
#define DC_IN2  8

// ── MOTION PARAMETERS ───────────────────────────────────────
//                          SIM    HW
#define NUM_ROWS         4
#define STEPS_PER_ROW    6  //  6  → 300  steps per row advance
#define STEPS_LOWER      8  //  8  → 500  steps to lower inner box
#define STEPS_ROT_120    5  //  5  →  67  steps for 120° rotation

// ── TIMING (ms) ─────────────────────────────────────────────
//                               SIM    HW
#define STEP_DELAY_H      8   //   8  →   3  ms between steps (lower = faster)
#define STEP_DELAY_V     10   //  10  →   5
#define STEP_DELAY_R     10   //  10  →   7

#define ROW_FILL_TIME   300   // 300  → 3000 ms dwell per row
#define PHASE_GAP       400   // 400  →  500 gap between phases — lets Proteus flush queue
#define DC_OPEN_TIME    600   // 600  → 1500 ms DC motor open duration
#define DC_HOLD_OPEN    300   // 300  → 1000 ms hold base open
#define DC_CLOSE_TIME   600   // 600  → 1500 ms DC motor close duration
#define CYCLE_DELAY     800   // 800  → 6000 ms between full cycles

// ── FULL-STEP SEQUENCE TABLE ─────────────────────────────────
// Standard 4-step bipolar stepper full-step sequence
// Each row = one step: {IN1, IN2, IN3, IN4}
// Forward  = step index 0→1→2→3→0→...
// Backward = step index 3→2→1→0→3→...
const int STEP_SEQ[4][4] = {
  {1, 0, 1, 0},   // Step 0
  {0, 1, 1, 0},   // Step 1
  {0, 1, 0, 1},   // Step 2
  {1, 0, 0, 1}    // Step 3
};

// Track current step position for each motor
int stepPosH = 0;
int stepPosV = 0;
int stepPosR = 0;

// ════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(9600);

  // Set all stepper pins as output
  pinMode(H_IN1, OUTPUT); pinMode(H_IN2, OUTPUT);
  pinMode(H_IN3, OUTPUT); pinMode(H_IN4, OUTPUT);

  pinMode(V_IN1, OUTPUT); pinMode(V_IN2, OUTPUT);
  pinMode(V_IN3, OUTPUT); pinMode(V_IN4, OUTPUT);

  pinMode(R_IN1, OUTPUT); pinMode(R_IN2, OUTPUT);
  pinMode(R_IN3, OUTPUT); pinMode(R_IN4, OUTPUT);

  // DC motor pins
  pinMode(DC_ENA, OUTPUT);
  pinMode(DC_IN1, OUTPUT);
  pinMode(DC_IN2, OUTPUT);

  // Start with everything off
  deenergiseH();
  deenergiseV();
  deenergiseR();
  dcStop();

  Serial.println(F("BISCUIT PACKER SIM READY"));
  delay(500);
}

// ════════════════════════════════════════════════════════════
void loop() {
  Serial.println(F("--- CYCLE START ---"));

  phase1_FillRows();
  delay(PHASE_GAP);          // ← let Proteus settle between phases

  phase2_RotateToCarton();
  delay(PHASE_GAP);

  phase3_LowerBox();
  delay(PHASE_GAP);

  phase4_OpenAndClose();
  delay(PHASE_GAP);

  phase5_RaiseBox();
  delay(PHASE_GAP);

  phase6_RotateBack();

  Serial.println(F("--- CYCLE END ---"));
  delay(CYCLE_DELAY);
}

// ════════════════════════════════════════════════════════════
//  PHASE FUNCTIONS
// ════════════════════════════════════════════════════════════

// ── PHASE 1 — Horizontal fill ────────────────────────────────
// Move H forward one row at a time, dwell, then return home
void phase1_FillRows() {
  Serial.println(F("[P1] Fill rows"));

  delay(ROW_FILL_TIME);                         // Row 1 — already at home

  for (int row = 2; row <= NUM_ROWS; row++) {
    Serial.print(F("  row ")); Serial.println(row);
    stepMotor('H', STEPS_PER_ROW, true);        // move forward
    deenergiseH();
    delay(ROW_FILL_TIME);
  }

  // Return to row 1
  Serial.println(F("  return home"));
  stepMotor('H', STEPS_PER_ROW * (NUM_ROWS - 1), false);  // reverse
  deenergiseH();
}

// ── PHASE 2 — Rotate to carton ───────────────────────────────
void phase2_RotateToCarton() {
  Serial.println(F("[P2] Rotate to carton"));
  stepMotor('R', STEPS_ROT_120, true);
  deenergiseR();
}

// ── PHASE 3 — Lower inner box ────────────────────────────────
void phase3_LowerBox() {
  Serial.println(F("[P3] Lower box"));
  stepMotor('V', STEPS_LOWER, true);
  deenergiseV();
}

// ── PHASE 4 — DC motor open/close base ──────────────────────
void phase4_OpenAndClose() {
  Serial.println(F("[P4] Open base"));
  dcForward();
  delay(DC_OPEN_TIME);
  dcStop();
  delay(DC_HOLD_OPEN);
  Serial.println(F("[P4] Close base"));
  dcReverse();
  delay(DC_CLOSE_TIME);
  dcStop();
}

// ── PHASE 5 — Raise inner box ────────────────────────────────
void phase5_RaiseBox() {
  Serial.println(F("[P5] Raise box"));
  stepMotor('V', STEPS_LOWER, false);          // exact reverse of phase 3
  deenergiseV();
}

// ── PHASE 6 — Rotate back ────────────────────────────────────
void phase6_RotateBack() {
  Serial.println(F("[P6] Rotate back"));
  stepMotor('R', STEPS_ROT_120, false);        // exact reverse of phase 2
  deenergiseR();
}

// ════════════════════════════════════════════════════════════
//  CORE STEPPER FUNCTION
// ════════════════════════════════════════════════════════════
//
//  motor  = 'H', 'V', or 'R'
//  steps  = number of steps to move
//  fwd    = true → forward (index 0→3), false → backward (index 3→0)
//
//  Each call to this function steps one motor only.
//  Uses the 4-step full-step sequence table (STEP_SEQ).
//  STEP_DELAY_x controls how many milliseconds between steps.
//
void stepMotor(char motor, int steps, bool fwd) {
  int delayMs;
  int *pos;

  // Select which motor and its step delay
  if      (motor == 'H') { delayMs = STEP_DELAY_H; pos = &stepPosH; }
  else if (motor == 'V') { delayMs = STEP_DELAY_V; pos = &stepPosV; }
  else                   { delayMs = STEP_DELAY_R; pos = &stepPosR; }

  for (int i = 0; i < steps; i++) {

    // Advance step index
    if (fwd) {
      *pos = (*pos + 1) % 4;
    } else {
      *pos = (*pos + 3) % 4;   // +3 mod 4 = -1 without negative numbers
    }

    // Write coil pattern from sequence table
    if (motor == 'H') {
      digitalWrite(H_IN1, STEP_SEQ[*pos][0]);
      digitalWrite(H_IN2, STEP_SEQ[*pos][1]);
      digitalWrite(H_IN3, STEP_SEQ[*pos][2]);
      digitalWrite(H_IN4, STEP_SEQ[*pos][3]);
    }
    else if (motor == 'V') {
      digitalWrite(V_IN1, STEP_SEQ[*pos][0]);
      digitalWrite(V_IN2, STEP_SEQ[*pos][1]);
      digitalWrite(V_IN3, STEP_SEQ[*pos][2]);
      digitalWrite(V_IN4, STEP_SEQ[*pos][3]);
    }
    else {
      digitalWrite(R_IN1, STEP_SEQ[*pos][0]);
      digitalWrite(R_IN2, STEP_SEQ[*pos][1]);
      digitalWrite(R_IN3, STEP_SEQ[*pos][2]);
      digitalWrite(R_IN4, STEP_SEQ[*pos][3]);
    }

    delay(delayMs);   // hold coil pattern for one step period
  }
}

// ════════════════════════════════════════════════════════════
//  DC MOTOR HELPERS
// ════════════════════════════════════════════════════════════
//
//  FIX: ENA is driven with digitalWrite(HIGH) not analogWrite()
//  Reason: Proteus L298N model treats ENA as a logic enable pin.
//  analogWrite() produces a PWM signal (rapidly toggling HIGH/LOW).
//  The L298N model in Proteus disables on every LOW pulse,
//  so the motor sees net zero drive. digitalWrite(HIGH) keeps
//  ENA permanently enabled, IN1/IN2 control direction.
//  On real hardware: swap back to analogWrite(DC_ENA, DC_SPEED)
//  for speed control.
//
void dcForward() {
  digitalWrite(DC_ENA, HIGH);    // FIX: HIGH not analogWrite
  digitalWrite(DC_IN1, HIGH);
  digitalWrite(DC_IN2, LOW);
}

void dcReverse() {
  digitalWrite(DC_ENA, HIGH);    // FIX: HIGH not analogWrite
  digitalWrite(DC_IN1, LOW);
  digitalWrite(DC_IN2, HIGH);
}

void dcStop() {
  digitalWrite(DC_ENA, LOW);     // pull ENA LOW to stop
  digitalWrite(DC_IN1, LOW);
  digitalWrite(DC_IN2, LOW);
}

// ════════════════════════════════════════════════════════════
//  DE-ENERGISE HELPERS
// ════════════════════════════════════════════════════════════
//
//  Writes all 4 coil pins LOW after a move completes.
//  On hardware: prevents L293D and motor from overheating at idle.
//  In Proteus: removes the held coil state from the simulation
//  queue so it does not generate spurious motor movement
//  after the phase ends.
//
void deenergiseH() {
  digitalWrite(H_IN1,LOW); digitalWrite(H_IN2,LOW);
  digitalWrite(H_IN3,LOW); digitalWrite(H_IN4,LOW);
}
void deenergiseV() {
  digitalWrite(V_IN1,LOW); digitalWrite(V_IN2,LOW);
  digitalWrite(V_IN3,LOW); digitalWrite(V_IN4,LOW);
}
void deenergiseR() {
  digitalWrite(R_IN1,LOW); digitalWrite(R_IN2,LOW);
  digitalWrite(R_IN3,LOW); digitalWrite(R_IN4,LOW);
}
