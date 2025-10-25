#include <Arduino.h>
#include <P1AM.h>
#include <motorEncoder.h>

// Inputs
int modInput = 1;
int vertMotorSW = 1;
int vertMotorPulse = 5;
int horzMotorSW = 2;
int horzMotorPulse = 7;
int rotMotorSW = 3;
int rotMotorPulse = 9;
int whiteWaiting = 11;
int blueWaiting = 12;
int redWaiting = 13;
int warehouseReady = 14;

// Outputs
int modOutput = 2;
int vertMotorUp = 1;
int vertMotorDown = 2;
int horzMotorBack = 3;
int horzMotorForw = 4;
int rotMotorCW = 5;
int rotMotorCCW = 6;
int compressor = 7;
int valveVacuum = 8;
int warehouseSignal = 9;

// Position Values
//                   w    r    b
int rotSortPos[] = {220, 182, 150};
int horzSortPos[] = {181, 214, 290};
int vertSortPos[] = {400, 400, 400};

//                   w    r    b
int rotWarePos[] = {675, 675, 675};
int horzWarePos[] = {111, 111, 111};
int vertWarePos[] = {20, 20, 20};

// Variables
int color;

// motorEncoder(int mInput, int mOutput, int pCCW, int pCW, int pEncoder, int sw)
motorEncoder vertMotor(modInput, modOutput, vertMotorDown, vertMotorUp, vertMotorPulse, vertMotorSW);
motorEncoder horzMotor(modInput, modOutput, horzMotorForw, horzMotorBack, horzMotorPulse, horzMotorSW);
motorEncoder rotMotor(modInput, modOutput, rotMotorCCW, rotMotorCW, rotMotorPulse, rotMotorSW);

enum machineStates {
  home,
  moveToSortline,
  pickup,
  moveToWarehouse,
  dropoff
};


machineStates currentState = home;

void setup() {
  Serial.begin(9600);

  while (!P1.init()) {
    delay(1);
  }

  P1.writeDiscrete(true, modOutput, compressor);

  vertMotor.Home();
  horzMotor.Home();
  rotMotor.Home();

  currentState = home;

}

void loop() {
  switch (currentState) {
    case home:
      vertMotor.Home();
      horzMotor.Home();
      rotMotor.Home();

      if (P1.readDiscrete(modInput, whiteWaiting)) {
        color = 0;
        currentState = moveToSortline;
      } else if (P1.readDiscrete(modInput, redWaiting)) {
        color = 1;
        currentState = moveToSortline;
      } else if (P1.readDiscrete(modInput, blueWaiting)) {
        color = 2;
        currentState = moveToSortline;
      }
    break;
    case moveToSortline:
      P1.writeDiscrete(true, modOutput, warehouseSignal);
      while (!rotMotor.moveTo(rotSortPos[color])) {
      }
      while (!horzMotor.moveTo(horzSortPos[color])) {
      }
      currentState = pickup;
    break;
    case pickup:
      while (!vertMotor.moveTo(vertSortPos[color])) {
      }
      P1.writeDiscrete(true, modOutput, valveVacuum);
      vertMotor.Home();
      currentState = moveToWarehouse;
    break;
    case moveToWarehouse:
      horzMotor.Home();
      rotMotor.Home();
      while (!rotMotor.moveTo(rotWarePos[color])) {
      }
      while (!horzMotor.moveTo(horzWarePos[color])) {
      }
      currentState = dropoff;
    break;
    case dropoff:
      while (!vertMotor.moveTo(vertWarePos[color])) {
      }
      while (!P1.readDiscrete(modInput, warehouseReady)) {
        delay(1);
      }
      P1.writeDiscrete(false, modOutput, valveVacuum);
      delay(200);
      P1.writeDiscrete(false, modOutput, warehouseSignal);
      currentState = home;
    break;
  }
}