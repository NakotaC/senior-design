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
    oi_distance_encoder(sensor, 1); 

    double total_dist = -5;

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
        double delta = oi_distance_encoder(sensor, 0);
         if (delta < -5.0 || delta > 5.0)
        {
            uart_sendStr("REJECTED delta: ");
            uart_sendInt((int)delta);
            uart_sendStr("\n");
            continue;
        }
        total_dist += delta;
        uart_sendStr("Distance: ");
        uart_sendInt((int)total_dist);
        uart_sendStr("\n");

        if(total_dist < 0 || total_dist > 4000){
            uart_sendStr("Distance ERROR");
            continue;
        }
    }    
    // stop at end
    oi_setWheels(0,0);

    return;
}

void move_backward(oi_packet_t *sensor, double distance_mm, int16_t speed)
{
    oi_update(sensor);
    oi_distance_encoder(sensor, 1);

    double total_dist = 0;

    if (speed > 500) speed = 500;

    oi_setWheels(-speed, -speed);  // drive backwards

    while (total_dist < distance_mm)  // both positive, same logic as forward
    {
        oi_update(sensor);
        double delta = oi_distance_encoder(sensor, 0);

        // Negate delta since wheels go backward (encoder returns negative values)
        delta = -delta;

        if (delta < -5.0 || delta > 5.0)
        {
            uart_sendStr("REJECTED delta: ");
            uart_sendInt((int)delta);
            uart_sendStr("\n");
            continue;
        }

        total_dist += delta;

        uart_sendStr("Back Distance: ");
        uart_sendInt((int)total_dist);
        uart_sendStr("\n");

        if (total_dist < 0 || total_dist > 4000)
        {
            uart_sendStr("Distance ERROR\n");
            continue;
        }
    }

    oi_setWheels(0, 0);
}

void turn_right(oi_packet_t *sensor, double degrees, double speed)
{
    double total_angle = 0;

    if (speed > 500) speed = 500;

    // Prime: initialize encoder baseline with a fresh sensor read
    oi_update(sensor);
    oi_degrees_encoder(sensor, 1);  // consumes first_pass, sets prevLeft/prevRight
    oi_setWheels((int16_t)speed, (int16_t)-speed);

    while (total_angle < degrees-7)
    {
        oi_update(sensor);

        double delta = -oi_degrees_encoder(sensor, 0);

        if (delta < -5.0 || delta > 5.0)
        {
            uart_sendStr("REJECTED delta: ");
            uart_sendInt((int)delta);
            uart_sendStr("\n");
            continue;
        }

        total_angle += delta;

        if(total_angle < 0 || total_angle > 100){
             uart_sendStr("Angle ERROR");
            continue;
        }
        uart_sendStr("Angle: ");
        uart_sendInt((int)total_angle);
        uart_sendStr("\n");
    }

    oi_setWheels(0, 0);
}

void turn_left(oi_packet_t *sensor, double degrees, double speed)
{
    turn_right(sensor, -degrees, speed);
}
