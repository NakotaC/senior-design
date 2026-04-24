#include <movement.h>
#include <Timer.h>
#define MOVE_P 3.0
#define MOVE_I 0.0
#define MOVE_D 0.0
#define MOVE_DEADBAND 10.0

#define TURN_P 6.0
#define TURN_I 0.0
#define TURN_D 2.0
#define TURN_DEADBAND 0.7

#define RAMP_STEP 20.0

extern void send_gui_telemetry(oi_packet_t *sensor);


void move_forward(oi_packet_t *sensor, double distance_mm, int16_t speed)
{
        oi_update(sensor);

    double total_dist = 0;

    if(speed > 500){
        speed = 500;
    }

        // apply output
    oi_setWheels(speed, speed);

    // while not at destination
    while(total_dist < distance_mm)
    {
        // integrate the distance
        oi_update(sensor);
        total_dist += oi_distance_encoder(sensor);
    }

    simple_delay(1000);
    
    // stop at end
    oi_setWheels(0,0);

    return;
}

void move_backward(oi_packet_t *sensor, double distance_mm, double speed){
    double backDist = -distance_mm;
    move_forward(sensor, backDist, -speed);
}

void turn_right(oi_packet_t *sensor, double degrees, double speed)
{
    degrees *= -1.00;

    double total_angle = 0;
    double turnLastError = 0;
    double turnErrorTotal = 0;
    double ramp = 0.0;

     if(speed > 500){
        speed = 500;
    }


    // while not at destination
        while(total_angle < degrees)
        {
            // integrate the distance
            oi_update(sensor);
            // total_angl`e += sensor->angle;

            // apply output
            oi_setWheels((int16_t) speed, (int16_t) -speed);
        }

        // stop at end
        oi_setWheels(0,0);
}

void turn_left(oi_packet_t *sensor, double degrees, double speed)
{
    turn_right(sensor, -degrees, speed);
}
