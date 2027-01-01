#pragma once

/*
  Planta contains the control logic of the self watering plant: sensors, relay and the perceptron.
*/
 

void planta_init(void);          // Initializes whatever its needed
void planta_tick(void);          // Non blocking way of managing the workflow of Selfy-Water's principle
void planta_set_auto(bool on); // Sets the workflow to auto or manual. For manual the application is needed.
unsigned int planta_umiditate(void); //Returns the plants humidity ranging from 0 to about 55k
unsigned int planta_lumen(void); //Returns the surrounding light intensity(aproximate with a low accuracy because of the photoresistor) ranging from 0 to about 10k
unsigned int planta_water_level(void);// Returns current waterlevel
bool planta_manual_water(); //Toggles manual watering. Returns a bool stating its state.
