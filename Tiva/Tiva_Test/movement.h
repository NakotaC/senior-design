
#include <open_interface.h>

void move_forward(oi_packet_t *sensor, double distance_mm, int16_t speed);
void move_backward(oi_packet_t *sensor, double distance_mm, int16_t speed);

void turn_right(oi_packet_t *sensor_data, double degrees, double speed);
void turn_left(oi_packet_t *sensor_data, double degrees, double speed);
