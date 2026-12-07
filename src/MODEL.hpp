/*
community stappen
netto = huishouden + huishouden
buurtaccu =
netto + accu
kosten
windmolen
netto
co2
*/

// All model debug output is controlled by DEBUG_MODEL in global.h
#include "global.h"
#define debug_MODEL_DETAILED DEBUG_MODEL
#define debug_MODEL_NETTOS DEBUG_MODEL
#define debug_MODEL_KPIS DEBUG_MODEL
#define debug_MODEL_Vis DEBUG_MODEL

// #define hour_view 1
// byte hour = 13;
// byte last_hour = 0;

#ifndef MODEL_H
#define MODEL_H
#include <Arduino.h>

#define windmill_daily 12.0

// object ids (house_id, ...) live in global.h

#define accu_house_cap 4.0
#define accu_house_speed 2.0

#define accu_community_cap 6.0
#define accu_community_speed 4.0

// #define accu_community_cap 25.0 old
// #define accu_community_speed 15.0

#define price_in 0.35  // buy price in euro per kwh
#define price_out 0.35 // sell price in euro per kwh
#define co2_in 0.456   // co2 in kg per kwh

// Profiles may be corrected in the code, depending on variables.
// ASSUMED THIS IS SUMMER PROFILE
float profile_house_0[24] = {-0.221809924, -0.24953578, -0.166361176, -0.138631464, -0.166361176, -0.180220561, -0.221812052, -0.332713804, -0.609976732, -0.360443516, -0.291127784, -0.277262928, -0.277262928, -0.277262928, -0.291127784, -0.30499264, -0.332713804, -0.38816468, -0.618293936, -0.83180588, -0.776337908, -0.69315732, -0.277262928, -0.263360367};
float profile_ev_0[24] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1.0944, -1.0944, -1.0944, -1.0944, -1.0944, 0};
float profile_ev_utility[24] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1.0944, -1.0944, -1.0944, -1.0944, -1.0944, 0};
float profile_solar_0[24] = {0, 0, 0, 0, 0, 0, 0.02575, 0.0515, 0.12875, 0.309, 0.309, 0.38625, 0.64375, 1.8025, 0.64375, 0.38625, 0.2575, 0.12875, 0.0515, 0.02575, 0, 0, 0, 0}; // half home solar
// float profile_solar_1[24] = { 0, 0, 0, 0, 0, 0, 0.0515, 0.103, 0.2575, 0.618, 0.618, 0.7725, 1.2875, 3.605, 1.2875, 0.7725, 0.515, 0.2575, 0.103, 0.0515, 0, 0, 0, 0 }; first solar value (hole home solar)
float profile_wp_0[24] = {-0.17611336, -0.17611336, -0.17611336, -0.17611336, -0.17611336, -0.17611336, -0.17611336, -0.352226721, -0.880566802, -0.704453441, -0.774898785, -0.704453441, -0.528340081, -0.17611336, -0.17611336, -0.528340081, -0.704453441, -0.17611336, -0.17611336, -0.17611336, -0.352226721, -0.528340081, -0.352226721, -0.17611336};

// WINTERPROFILES
// NEED TO REPLACE ARRAY WITH CORRECT DATA FROM EXCEL LIST
float profile_winter_house[24] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
float profile_winter_ev_0[24] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
float profile_winter_ev_utility[24] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
float profile_winter_solar_0[24] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
float profile_winter_wp_0[24] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

const byte house_pos[] = {0, 1, 2, 3, 4, 5, 6, 7};
const byte accu_pos[] = {8};
const byte windmill_pos[] = {0, 1, 2, 3, 4, 5, 6, 7};
const byte grid_pos[] = {0, 1, 2, 3, 4, 5, 6, 7};

float external_community[3] = {0};

#define max_house_connection_24 24
#define max_windmill_connection_24 24
#define max_grid_connection_24 48
#define max_accu_connection_24 24
#define max_house_connection_1 2
#define max_windmill_connection_1 2
#define max_grid_connection_1 4
#define max_accu_connection_1 2
// bool hour_view = true;
// bool congestion_active = true;

void profile_modifier(bool);
short visualisation(byte type, float total, float max, byte red_leds);
void model(byte ObjectId[9], bool Subobjects[9][6], short (&led_array)[9], byte (&kpis)[3], float (&kpi_values)[3]);
void calc_totals(float (&input)[24], float (&output)[3]);
void calc_house(bool (&Subobjects)[6], float (&netto)[24], float (&totals)[3]);
void calc_windmill(float (&required)[24], float (&netto)[24], float (&totals)[3]);
void calc_grid(byte amount_of_grids, float (&grids_netto)[24], float (&grid)[24], float (&grid_totals)[3]);

void accu(float (&input)[24], float (&output)[24], float accu_cap, float accu_speed, float (&totals)[3]);
byte get_selfconsumption(float houses_output, float accu_output, byte solar_total);
byte get_selfconsumption_hour(float houses_netto, float accu_netto, byte solar_total);
byte get_subobject_count(bool Subobjects[9][6], byte Subobject_id);
void print24h(float (&input)[24]);
void print3totals(float (&input)[3]);
float mapf(float x, float in_min, float in_max, float out_min, float out_max);
void community_energy_help(float (&local_community)[3], float (&extern_community)[3], float (&output)[3]);

void model(byte ObjectId[9], bool Subobjects[9][6], short (&led_array)[9], byte (&kpis)[3], float (&kpi_values)[3])
{
    // Modify profiles for winter
    bool winter = false; //  Change "false" for variable from UI
    profile_modifier(winter);

    // temp
    byte day_kpis[3];
    byte hour_kpis[3];

    float max_house_connection = 0;
    float max_grid_connection = 0;
    float max_windmill_connection = 0;
    float max_accu_connection = 0;

    if (hour_view)
    {
        max_house_connection = max_house_connection_1;
        max_grid_connection = max_grid_connection_1;
        max_windmill_connection = max_windmill_connection_1;
        max_accu_connection = max_accu_connection_1;
    }
    else
    {
        max_house_connection = max_house_connection_24;
        max_grid_connection = max_grid_connection_24;
        max_windmill_connection = max_windmill_connection_24;
        max_accu_connection = max_accu_connection_24;
    }
    // Serial.println("Start of model function");
    // Serial.println(sizeof(windmill_pos)/sizeof(int));
    float houses[sizeof(house_pos)][24] = {0};
    float houses_totals[sizeof(house_pos)][3] = {0};
    float houses_netto[24] = {0};
    float houses_netto_totals[3] = {0};

    //------houses

    for (int i = 0; i < sizeof(house_pos); i++) // houses
    {
        if (ObjectId[house_pos[i]] == 0) // no house detected
            ;
        else if (ObjectId[house_pos[i]] == house_id) // if a house is detected
        {
            calc_house(Subobjects[house_pos[i]], houses[i], houses_totals[i]);
        }
    }

// debug printing
#if debug_MODEL_DETAILED
    Serial.println("Houses: ");
    for (int i = 0; i < sizeof(house_pos); i++) // houses
    {
        print24h(houses[i]);
    }
#endif

    for (int i = 0; i < sizeof(house_pos); i++) // houses netto
    {
        for (int j = 0; j < 24; j++) // houses
        {
            houses_netto[j] += houses[i][j];
        }
    }
    calc_totals(houses_netto, houses_netto_totals);

#if debug_MODEL_NETTOS
    Serial.println("Houses netto: ");
    print24h(houses_netto);
    print3totals(houses_netto_totals);
#endif

    //-------accu
    float accus[sizeof(accu_pos)][24] = {0};
    float accus_totals[sizeof(accu_pos)][3] = {0};
    float accus_netto[24] = {0};
    float accus_netto_totals[3] = {0};
    bool firstaccu = true;
    for (int i = 0; i < sizeof(accu_pos); i++) // accus
    {
        if (ObjectId[accu_pos[i]] == 0)
            ;                                      // no object is detected
        else if (ObjectId[accu_pos[i]] == accu_id) // check if a accu is detected
        {
            byte total_sub_accus = 0;
            for (byte j = 0; j < 4; j++)
            {
                if (Subobjects[accu_pos[i]][j])
                    total_sub_accus++;
            }
            DBG(DEBUG_MODEL, "[MODEL] Community batteries on pos %u: %u\n", accu_pos[i], total_sub_accus);
            if (total_sub_accus > 0)
            {
                if (firstaccu)
                {
                    accu(houses_netto, accus[i], accu_community_cap * total_sub_accus, accu_community_speed * total_sub_accus, houses_netto_totals);
                    firstaccu = false;
                } // add first community accu
                else
                    accu(accus[i - 1], accus[i], accu_community_cap * total_sub_accus, accu_community_speed * total_sub_accus, accus_totals[i - 1]); // add next community accu

                calc_totals(accus[i], accus_totals[i]); // calculate total for the added accu
            }
        }
        else
        {
            // incorrect object is detected
        }
    }

    for (int i = 0; i < sizeof(accu_pos); i++) // loop through all accus
    {
        for (int j = 0; j < 24; j++) // loop through 24 hours
        {
            accus_netto[j] += accus[i][j]; // add accu value to accus_netto
        }
    }
    calc_totals(accus_netto, accus_netto_totals); // calculate accus_netto totals

#if debug_MODEL_DETAILED
    Serial.println("Accus: ");
    for (int i = 0; i < sizeof(accu_pos); i++)
    {
        print24h(accus[i]);
    }
#endif
#if debug_MODEL_NETTOS
    Serial.println("Accus netto: ");
    print24h(accus_netto);
    print3totals(accus_netto_totals);
#endif
    //-------windmill
    float windmills[sizeof(windmill_pos)][24] = {0};
    float windmills_totals[sizeof(windmill_pos)][3] = {0};
    float windmills_netto[24] = {0};
    float windmills_netto_totals[3] = {0};

    float temp_nettos[24] = {};
    for (int i = 0; i < 24; i++)
    {
        temp_nettos[i] = houses_netto[i] + accus_netto[i];
    }

    for (int i = 0; i < sizeof(windmill_pos); i++) // windmill visualisation
    {
        if (ObjectId[windmill_pos[i]] == 0)
            ;                                              // no object detected
        else if (ObjectId[windmill_pos[i]] == windmill_id) // check if object is a windmill
        {
            calc_windmill(temp_nettos, windmills[i], windmills_totals[i]); // calculate userprofile
            for (int j = 0; j < 24; j++)
            {
                temp_nettos[j] = temp_nettos[j] + windmills[i][j];
            }
        }
        else
        {
            // incorrect object detected
        }
    }

    for (int i = 0; i < sizeof(windmill_pos); i++) // loop through all windmills
    {
        for (int j = 0; j < 24; j++) // loop to 24 hours
        {
            windmills_netto[j] += windmills[i][j]; // add windmill value to windmills_netto
        }
    }
    calc_totals(windmills_netto, windmills_netto_totals); // calculate totals from windmill_netto

#if debug_MODEL_DETAILED
    Serial.println("Windmills: ");
    for (int i = 0; i < sizeof(windmill_pos); i++) // houses
    {
        print24h(windmills[i]);
    }
#endif
#if debug_MODEL_NETTOS
    Serial.println("Windmills netto: ");
    print24h(windmills_netto);
    print3totals(windmills_netto_totals);
#endif
    // grid
    float grids[sizeof(grid_pos)][24] = {0};
    float grids_totals[sizeof(grid_pos)][3] = {0};
    float grids_netto[24] = {0};
    float local_grids_netto_totals[3] = {0};
    float grids_netto_totals[3] = {0};

    for (int i = 0; i < 24; i++) // loop throuh 24 hours
    {
        grids_netto[i] += houses_netto[i];    // add houses_netto
        grids_netto[i] += accus_netto[i];     // add accus_netto
        grids_netto[i] += windmills_netto[i]; // add windmills_netto
    }
    calc_totals(grids_netto, grids_netto_totals); // calculate totals from grids_netto

    byte amount_of_grids = 0;
    for (int i = 0; i < sizeof(grid_pos); i++) // check how many grids are present on the board
    {
        if (ObjectId[grid_pos[i]] == grid_id)
            amount_of_grids++;
    }

    for (int i = 0; i < sizeof(grid_pos); i++) // check how many grids are present on the board
    {
        if (ObjectId[grid_pos[i]] == grid_id) // check if object is a windmill
        {
            calc_grid(amount_of_grids, grids_netto, grids[i], grids_totals[i]); // calculate userprofile
        }
    }

    // HERE NEEDS TO COME CODE THAT MANIPULATES THE "grids_netto_totals" WITH THE OTHER BOARD WHEN NEEDED
    // TEMP VARIABLE DOES NEED TO LINK UP IN THE FUTURE!
    float DUMMY_grids_netto_totals_EXTERN[3] = {0};
    grids_netto_totals[2] += external_community[2];

    // (debug text used to be printed to Serial2 here, i.e. sent to the OTHER board
    //  over the interconnect. Moved to the debug port.)
    DBG(DEBUG_MODEL, "[MODEL] netto grids total %.2f | external community %.2f\n", grids_netto_totals[2], external_community[2]);
    community_energy_help(local_grids_netto_totals, DUMMY_grids_netto_totals_EXTERN, grids_netto_totals);

#if debug_MODEL_DETAILED
    Serial.println("Grids: ");
    for (int i = 0; i < sizeof(grid_pos); i++) // houses
    {
        print24h(grids[i]);
    }
#endif
#if debug_MODEL_NETTOS
    Serial.println("Grids netto: ");
    print24h(grids_netto);
    print3totals(grids_netto_totals);
#endif
    // kpi's

    //---red vs green leds
    byte red_leds = 0;

    if (hour_view)
    {
        if (houses_netto[hour] < 0)
        {
            float temp_house_in = 0;
            for (int i = 0; i < sizeof(house_pos); i++) // loop through all houses
            {
                if (houses[i][hour] < -0.01)
                    temp_house_in += houses[i][hour];
            }
            float temp_grid_in = 0;
            for (int i = 0; i < sizeof(grid_pos); i++) // loop through all houses
            {
                if (grids[i][hour] < -0.01)
                    temp_grid_in += grids[i][hour];
            }
            float temp_ratio = 0;
            if (temp_house_in != 0)
                temp_ratio = temp_grid_in / temp_house_in;
            else
                temp_ratio = 1;
            if (temp_ratio > 0.99)
                red_leds = 7;

            else
                red_leds = temp_ratio * 7.0;
            DBG(DEBUG_MODEL, "[MODEL] Temp ratio (hour): %.2f\n", temp_ratio);
            if (temp_ratio > 0.01 & red_leds == 0)
                red_leds = 1;
        }
        else
            red_leds = 0;
    }
    else
    {
        // if(grids_netto_totals[0] < 0)

        float temp_house_in = 0;
        float temp_grid_in = 0;
        float temp_ratio = 0;
        for (int i = 0; i < 24; i++)
        {
            for (int j = 0; j < sizeof(house_pos); j++) // loop through all houses
            {
                if (houses[j][i] < -0.01)
                    temp_house_in += houses[j][i];
            }
            for (int j = 0; j < sizeof(grid_pos); j++) // loop through all houses
            {
                if (grids[j][i] < -0.01)
                    temp_grid_in += grids[j][i];
            }
            if (temp_house_in != 0)
                temp_ratio += temp_grid_in / temp_house_in;
            else
                temp_ratio += 1;
        }
        temp_ratio = temp_ratio / 24.0;
        DBG(DEBUG_MODEL, "[MODEL] Temp ratio (day): %.2f\n", temp_ratio);

        //  Serial.print("TEMP: Grid total in: ");
        //  Serial.println(temp_grid_in);

        //  float temp_ratio = houses_netto[2] / grids_netto[1];
        if (temp_ratio > 0.99)
            red_leds = 7;

        else
            red_leds = temp_ratio * 7.0;
        if (temp_ratio > 0.01 & red_leds == 0)
            red_leds = 1;
    }
#if debug_MODEL_KPIS
    Serial.println("Red leds: ");
    Serial.println(red_leds);
#endif

    //---selfconsumption
    byte solar_count = get_subobject_count(Subobjects, 4) + get_subobject_count(Subobjects, 5);

    day_kpis[0] = get_selfconsumption(houses_netto_totals[1], accus_netto_totals[1], solar_count);
    if (hour_view)
        hour_kpis[0] = get_selfconsumption_hour(houses_netto[hour], accus_netto[hour], solar_count);

    /*
    byte solar_count = 0;
    for (int i = 0; i < 9; i++) {
      if (Subobjects[i][1]) solar_count++;  //add solar_count if solar subobject is active
    }
    float solar_total = 0;
    for (int i = 0; i < 24; i++) {
      solar_total += profile_solar_0[i];
    }
    solar_total = solar_total * solar_count;

    kpis[0] = (1 - ((houses_netto_totals[1] - accus_netto_totals[1]) / solar_total)) * 100;  //teruglevering na batterij delen door totale solar opwerkking

    #if debug_MODEL_KPIS
    Serial.println("Selfconsumption: ");
    Serial.println(kpis[0]);
    #endif
    */

    byte houses_count = 0;
    for (int i = 0; i < sizeof(house_pos); i++) // houses
    {
        if (ObjectId[house_pos[i]] == house_id)
            houses_count++;
    }
#if debug_MODEL_KPIS
    Serial.println("houses_count: ");
    Serial.println(houses_count);
#endif
    float max_energy = 0; // max energy per house
    float min_energy = 0; // min enegy per house
    for (int i = 0; i < 24; i++)
    {
        max_energy += profile_house_0[i];
        max_energy += profile_ev_0[i];
        max_energy += profile_wp_0[i];
        min_energy += profile_house_0[i];
        min_energy += profile_solar_0[i];
        min_energy += profile_solar_0[i];
    }
    min_energy = min_energy * houses_count;
    max_energy = max_energy * houses_count;

#if debug_MODEL_KPIS
    Serial.println("Min_energy: ");
    Serial.println(min_energy);
    Serial.println("Max_energy: ");
    Serial.println(max_energy);
#endif
    //--- cost percentage

    float cost = price_in * -houses_netto_totals[0] + price_out * -houses_netto_totals[1];

    float min_cost = 0;
    min_cost = -price_out * (max_house_connection_24 * houses_count);

    float max_cost = 0;
    max_cost = price_in * (max_house_connection_24 * houses_count);

/*
float min_cost = 0;
if (min_energy > 0) min_cost = -price_out * min_energy;
else min_cost = -price_in * min_energy;

float max_cost;
if (max_energy > 0) max_cost = -price_out * max_energy;
else max_cost = -price_in * max_energy;
*/
#if debug_MODEL_KPIS
    Serial.println("Min_cost: ");
    Serial.println(min_cost);
    Serial.println("Max_cost: ");
    Serial.println(max_cost);
    Serial.println("Cost: ");
    Serial.println(cost);
#endif

    day_kpis[1] = mapf(cost, min_cost, max_cost, 0.0, 100.0);

#if debug_MODEL_KPIS
    Serial.println("Cost percentage: ");
    Serial.println(day_kpis[1]);
#endif
    //--- cost per hour
    // float hour_max_energy =  houses_count;
    //(profile_house_0[hour] + profile_ev_0[hour])* houses_count;  //max energy per house
    // float hour_min_energy = (profile_house_0[hour] + profile_solar_0[hour])* houses_count;  //min enegy per house

#if debug_MODEL_KPIS
// Serial.println("Hour_Min_energy: ");
// Serial.println(hour_min_energy);
// Serial.println("Hour_Max_energy: ");
// Serial.println(hour_max_energy);
#endif

    float hour_cost = 0;
    float community_netto = houses_netto[hour] + accus_netto[hour];
    if (community_netto > 0)
    {
        hour_cost = -price_out * community_netto;
    }
    else
    {
        hour_cost = -price_in * community_netto;
    }
    float hour_min_cost = 0;
    // if (hour_min_energy > 0) hour_min_cost = -price_out * hour_min_energy;
    // else hour_min_cost = -price_in * hour_min_energy;
    hour_min_cost = (-price_out * max_house_connection_1 * houses_count) / 6;

    float hour_max_cost = 0;
    // if (hour_max_energy > 0) hour_max_cost = -price_out * hour_max_energy;
    // else hour_max_cost = -price_in * hour_max_energy;
    hour_max_cost = (price_in * max_house_connection_1 * houses_count) / 6;

#if debug_MODEL_KPIS
    Serial.println("Hour_Min_cost: ");
    Serial.println(hour_min_cost);
    Serial.println("Hour_Max_cost: ");
    Serial.println(hour_max_cost);
    Serial.println("Hour_Cost: ");
    Serial.println(hour_cost);
#endif

    hour_kpis[1] = mapf(hour_cost, hour_min_cost, hour_max_cost, 0, 100);

#if debug_MODEL_KPIS
    Serial.println("Hour Cost percentage: ");
    Serial.println(hour_kpis[1]);
#endif
    //--- co2 percentage
    float co2 = -grids_netto_totals[0] * co2_in;
    float max_co2 = 0;
    if (max_energy < 0)
        max_co2 = co2_in * -max_energy;
    day_kpis[2] = mapf(co2, 0, max_co2, 0, 100);

#if debug_MODEL_KPIS
    Serial.println("Co2 percentage: ");
    Serial.println(day_kpis[2]);
#endif

    //--- hour co2 percentage
    float hour_co2 = 0;

    if (grids_netto[hour] < 0)
    {
        hour_co2 = -co2_in * grids_netto[hour];
    }
    float hour_max_co2 = 0;
    hour_max_co2 = ((co2_in * max_house_connection_1) * houses_count) / 6;
    // if (hour_max_energy < 0) hour_max_co2 = co2_in * -hour_max_energy;
    hour_kpis[2] = mapf(hour_co2, 0.0, hour_max_co2, 0.0, 100.0);

#if debug_MODEL_KPIS
    Serial.println("Hour_Max_co2: ");
    Serial.println(hour_max_co2);
    Serial.println("Hour_co2: ");
    Serial.println(hour_co2);
#endif

#if debug_MODEL_KPIS
    Serial.println("Hour_Co2 percentage: ");
    Serial.println(hour_kpis[2]);
#endif

    // visualisiations check if grid can handle the required energy
    byte grids_count = 0;
    for (int i = 0; i < sizeof(grid_pos); i++) // check how many grid connections are pressent
    {
        if (ObjectId[grid_pos[i]] == grid_id)
            grids_count++;
    }
    float grids_total = 0;
    if (hour_view) // check what maximum connection to check
    {
        grids_total = grids_netto[hour];
    }
    else
    {
        grids_total = grids_netto_totals[2];
    }

    if (grids_count == 0 && grids_total != 0) // no grid connection available but it is nececairy
    {
        for (int i = 0; i < 9; i++)
        {
            led_array[i] = 0; // all connections are off
        }
    }
    /*else if ((abs(grids_total) > (grids_count * max_grid_connection))& congestion_active)  //grid connection overloaded. all other connections off
    {
      for (int i = 0; i < 8; i++) {
        led_array[i] = 0;  //all connections are off
      }
      for (int i = 0; i < sizeof(grid_pos); i++)  //grid visualisation
      {
        if(hour_view)
          {
            if(grids[i][hour] < 0) led_array[grid_pos[i]] = visualisation(grid_id,-grids[i][hour], max_grid_connection, 7);
            else led_array[grid_pos[i]] = visualisation(grid_id,-grids[i][hour], max_grid_connection, 0);
          }
          else
          {
            if(grids_totals[i][2] < 0) led_array[grid_pos[i]] = visualisation(grid_id,-grids_totals[i][2], max_grid_connection, 7);
            else led_array[grid_pos[i]] = visualisation(grid_id,-grids_totals[i][2], max_grid_connection, 0);
          }
        //if (ObjectId[grid_pos[i]] == grid_id) led_array[grid_pos[i]] = visualiasation_error;  //grid detected -> error shown because of congestion
      }
    }*/
    else // normal -> all connections calculated
    {
        for (int i = 0; i < sizeof(house_pos); i++) // houses
        {
            if (ObjectId[house_pos[i]] == 0)
                led_array[house_pos[i]] = 0;
            else if (ObjectId[house_pos[i]] == house_id) // if a house is detected
            {
                if (hour_view) // uren visualisatie
                {
                    if (houses[i][hour] > 0)
                        led_array[house_pos[i]] = visualisation(house_id, houses[i][hour], max_house_connection, 0);
                    else
                        led_array[house_pos[i]] = visualisation(house_id, houses[i][hour], max_house_connection, red_leds);
                }
                else // dag visualisatie
                {
                    if (houses_totals[i][2] > 0)
                        led_array[house_pos[i]] = visualisation(house_id, houses_totals[i][2], max_house_connection, 0);
                    else
                        led_array[house_pos[i]] = visualisation(house_id, houses_totals[i][2], max_house_connection, red_leds);
                }
            }
            else
            {
                // led_array[house_pos[i]] = visualiasation_error;
            }
        }

        for (int i = 0; i < sizeof(windmill_pos); i++) // windmill visualisation
        {
            if (ObjectId[windmill_pos[i]] == 0)
            {
                led_array[windmill_pos[i]] = 0;
            }
            else if (ObjectId[windmill_pos[i]] == windmill_id) // if a house is detected
            {
                if (hour_view)
                {
                    led_array[windmill_pos[i]] = visualisation(windmill_id, windmills[i][hour], max_windmill_connection, 0);
                }
                else
                {
                    led_array[windmill_pos[i]] = visualisation(windmill_id, windmills_totals[i][2], max_windmill_connection, 0);
                }
            }
            else
            {
                // led_array[windmill_pos[i]] = visualiasation_error;
            }
        }

        for (int i = 0; i < sizeof(accu_pos); i++) // windmill visualisation
        {
            if (ObjectId[accu_pos[i]] == 0)
                led_array[accu_pos[i]] = 0; // no object is detected
            else if (ObjectId[accu_pos[i]] == accu_id)
            {
                if (hour_view)
                {
                    led_array[accu_pos[i]] = visualisation(accu_id, accus[i][hour], max_accu_connection, 0);
                }
                else
                {
                    led_array[accu_pos[i]] = visualisation(accu_id, accus_totals[i][1], max_accu_connection, 0);
                }
            }
            // led_array[accu_pos[i]] = visualiasation_error;  //incorrect object is detected
        }

        for (int i = 0; i < sizeof(grid_pos); i++) // grid visualisation
        {
            if (ObjectId[grid_pos[i]] == 0)
                led_array[grid_pos[i]] = 0;
            else if (ObjectId[grid_pos[i]] == grid_id) // if a grid is detected
            {
                if (hour_view)
                {
                    if (grids[i][hour] < 0)
                        led_array[grid_pos[i]] = visualisation(grid_id, -grids[i][hour], max_grid_connection, 7);
                    else
                        led_array[grid_pos[i]] = visualisation(grid_id, -grids[i][hour], max_grid_connection, 0);
                }
                else
                {
                    if (grids_totals[i][2] < 0)
                        led_array[grid_pos[i]] = visualisation(grid_id, -grids_totals[i][2], max_grid_connection, 7);
                    else
                        led_array[grid_pos[i]] = visualisation(grid_id, -grids_totals[i][2], max_grid_connection, 0);
                }
            }
            else
            {
                // led_array[grid_pos[i]] = visualiasation_error;  //incorrect object is detected
            }
        }

        if ((digitalRead(IC_PIN_ROLE) == HIGH) && (external_community[3] > 0))
        {
            led_array[9] = visualisation(house_id, external_community[3], max_house_connection, 0);
        }
    }

#if debug_MODEL_Vis
    Serial.println("Visualisation bytes: ");
    for (int i = 0; i < 9; i++)
    {
        Serial.print(i);
        Serial.print("  ");
        Serial.print(led_array[i], BIN);
        Serial.println();
    }
#endif

    if (hour_view)
    {
        kpi_values[1] = hour_cost;
        kpis[0] = hour_kpis[0];
        kpis[1] = hour_kpis[1];
        kpis[2] = hour_kpis[2];
    }
    else
    {
        kpi_values[1] = cost;
        kpis[0] = day_kpis[0];
        kpis[1] = day_kpis[1];
        kpis[2] = day_kpis[2];
    }

    return;
}
void profile_modifier(bool winter)
{
    if (winter)
    {
        for (char i = 0; i < 24; i++)
        {
            profile_house_0[i] = profile_house_0[i] + profile_winter_house[i];
            profile_ev_0[i] = profile_ev_0[i] + profile_winter_ev_0[i];
            profile_solar_0[i] = profile_solar_0[i] + profile_winter_solar_0[i];
            profile_wp_0[i] = profile_wp_0[i] + profile_winter_wp_0[i];
        }
    }
    return;
}

void community_energy_help(float (&local_community)[3], float (&extern_community)[3], float (&output)[3])
{
    if ((extern_community[2] > 0) && (local_community[2] < 0))
    {
        while (local_community[2] != 0)
        {
            local_community[2] == local_community[2] + 1;
            extern_community[2] == extern_community[2] - 1;
        }
    }
    return;
}

void calc_totals(float (&input)[24], float (&output)[3])
{
    float neg = 0;
    float pos = 0;
    float total = 0;
    for (int i = 0; i < 24; i++) // totaal invoer
    {
        if (input[i] < 0)
            neg += input[i];
        else
            pos += input[i];
    }
    total = neg + pos;

    output[0] = neg;
    output[1] = pos;
    output[2] = total;
}

short visualisation(byte type, float total, float max, byte red_leds)
{
    short temp = 0;
    if (total < -0.01)
        bitWrite(temp, 8, 1);
    temp = temp | (red_leds << 4);

    total = ((abs(total) / max) * 15);
    byte intensity = total;
    if (total > 0.01 & intensity == 0)
        intensity = 1;
    if (intensity > 15)
        intensity = 15;

    temp = temp | intensity;

    if (congestion_active && intensity == 15)
        bitWrite(temp, 11, 1); // connection is overloaded
    if (type == grid_id)
        bitWrite(temp, 10, 1); // connection size bigger if grid
    if (type == accu_id && hour_view == false)
        bitWrite(temp, 9, 0); // no movement if accu
    else
        bitWrite(temp, 9, 1);
    return temp;
}

void calc_house(bool (&Subobjects)[6], float (&netto)[24], float (&totals)[3])
{
    float total_in = 0;
    float total_out = 0;
    for (int i = 0; i < 24; i++) // calculate house netto
    {
        netto[i] += profile_house_0[i]; // load base profile
        if (Subobjects[2])
            netto[i] += profile_wp_0[i]; // add wp
        if (Subobjects[3])
            netto[i] += profile_ev_0[i]; // add ev
        if (Subobjects[4])
            netto[i] += profile_solar_0[i]; // add solarpanels
        if (Subobjects[5])
            netto[i] += profile_solar_0[i]; // add solarpanels
    }

    if (Subobjects[0])
    {
        calc_totals(netto, totals);
        accu(netto, netto, accu_house_cap, accu_house_speed, totals); // add house battery
    }
    if (Subobjects[1])
    {
        calc_totals(netto, totals);
        accu(netto, netto, accu_house_cap, accu_house_speed, totals); // add second house battery
    }

    calc_totals(netto, totals);

    // return visualisation(totals[2] , max_windmill_connection);
}

void calc_windmill(float (&required)[24], float (&netto)[24], float (&totals)[3])
{
    for (int i = 0; i < 24; i++)
    {
        if (required[i] < 0) // energy from windmill required
        {
            if (required[i] <= -(windmill_daily / 24.0))
                netto[i] = windmill_daily / 24.0; // max capacity required
            else
                netto[i] = -required[i];
        }
        else
            netto[i] = 0;
        // netto[i] = windmill_daily / 24.0;
    }

    calc_totals(netto, totals);
}

void calc_grid(byte amount_of_grids, float (&grids_netto)[24], float (&grid)[24], float (&grid_totals)[3])
{
    for (int i = 0; i < 24; i++)
    {
        grid[i] = grids_netto[i] / amount_of_grids;
    }

    calc_totals(grid, grid_totals);
}

void accu(float (&input)[24], float (&output)[24], float accu_cap, float accu_speed, float (&totals)[3])
{
    float charging_limit = 0; // the maximum charge the battery will charge to
    if ((-totals[0]) > accu_cap)
        charging_limit = accu_cap;
    else
        charging_limit = -totals[0];

    int start_charging = 0;
    for (int i = 23; i >= 0; i--) // totaal invoer
    {
        if (input[i] >= 0)
            start_charging = i;
    }

    DBG(DEBUG_MODEL, "[MODEL] Accu start_charging hour: %d\n", start_charging);

    float last_charge = 0;
    float accu_charge = 0;

    for (int i = start_charging; i < 24; i++) // calculate house netto from first charge point
    {
        float charge_speed = 0; // limit charge and discharge speed to accu speed
        if (input[i] > accu_speed)
            charge_speed = accu_speed;
        else if (input[i] < -accu_speed)
            charge_speed = -accu_speed;
        else
            charge_speed = input[i];

        accu_charge = last_charge + charge_speed;

        if (accu_charge > charging_limit)
            accu_charge = charging_limit;
        else if (accu_charge < 0)
            accu_charge = 0;

        output[i] = output[i] + (last_charge - accu_charge);
        last_charge = accu_charge;
    }

    for (int i = 0; i < start_charging; i++) // calculate house netto from 0 to first charge point
    {
        float charge_speed = 0; // limit charge and discharge speed to accu speed
        if (input[i] > accu_speed)
            charge_speed = accu_speed;
        else if (input[i] < -accu_speed)
            charge_speed = -accu_speed;
        else
            charge_speed = input[i];

        accu_charge = last_charge + charge_speed; // charge accu

        if (accu_charge > charging_limit)
            accu_charge = charging_limit; // check if charge exceets min or max values
        else if (accu_charge < 0)
            accu_charge = 0;

        output[i] = output[i] + (last_charge - accu_charge); // return final charge value
        last_charge = accu_charge;
    }
}

void print24h(float (&input)[24])
{
    for (int i = 0; i < 24; i++)
    {
        Serial.print(input[i]);
        Serial.print("  ");
    }
    Serial.println();
}

void print3totals(float (&input)[3])
{
    Serial.print("  total in: ");
    Serial.print(input[0]);
    Serial.print("  total out: ");
    Serial.print(input[1]);
    Serial.print("  netto: ");
    Serial.print(input[2]);
    Serial.println();
}
byte get_selfconsumption_hour(float houses_netto, float accu_netto, byte solar_count)
{
    byte output;
    float solar_total = profile_solar_0[hour] * solar_count; // get total solar production for selected hour

    if (solar_total == 0)
        output = 0; // no solar production -> no selfconsumption
    else if (houses_netto < 0)
        output = 100; // solar production but also energy imported -> all generated energy is being used
    else              // solar producion but also energy exported
    {
        output = (1 - ((houses_netto + accu_netto) / solar_total)) * 100; // teruglevering na batterij delen door totale solar opwerkking
    }
#if debug_MODEL_KPIS
    Serial.println("Hour_Selfconsumption: ");
    Serial.println(output);
#endif
    return output;
}

byte get_selfconsumption(float houses_output, float accu_output, byte solar_count)
{
    byte output;

    float solar_total = 0;
    for (int i = 0; i < 24; i++)
    {
        solar_total += profile_solar_0[i];
    }
    solar_total = solar_total * solar_count;

    output = (1 - ((houses_output - accu_output) / solar_total)) * 100; // teruglevering na batterij delen door totale solar opwerkking

#if debug_MODEL_KPIS
    Serial.println("Day_Selfconsumption: ");
    Serial.println(output);
#endif
    return output;
}

byte get_subobject_count(bool Subobjects[9][6], byte Subobject_id)
{
    byte output = 0;
    for (int i = 0; i < 9; i++)
    {
        if (Subobjects[i][Subobject_id])
            output++; // add subobject it is active
    }
    return output;
}
float mapf(float x, float in_min, float in_max, float out_min, float out_max)
{
    if (x < in_min)
        return out_min;
    else if (x > out_max)
        return out_max;
    else
        return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
#endif