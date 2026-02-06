 /*
 * open_interface.c
 *
 *  Created on: Nov 9, 2025
 */

#include "open_interface.h"

oi_distance oi_distance_global;
oi_imu oi_imu_global;
oi_cliff oi_cliff_global;
oi_bump oi_bump_global;
oi_infrared oi_infrared_global;
oi_battery oi_battery_global;
oi_motors oi_motors_global;


#define SENSOR_PACKET_SIZE 72 // MAY NEED TO CHANGE IF USING DIFFERENT PACKETS

float motor_cal_factor_L = 1.00;
float motor_cal_factor_R = 1.00;

///	\brief Initialize UART for OI Communication and Debugging
///	internal function
void oi_uart_init(void){
    printf("[UART INIT]\n");
}

/// transmit character
///	internal function
void oi_uart_send_char(char data);

/// transmit character array
///	internal function
void oi_uart_send_str(const char *theData);


/// Receive from UART
///	internal function
char oi_uart_receive(void);

/// Update all sensor and store in oi_t struct
void oi_parsePacket(uint8_t, uint8_t* packet);

/// Send large data set from array
///	internal function
void oi_uart_send_buff(const uint8_t theData[], uint8_t theSize);

/**
 * Initialize open interface communication with IRobot.
 *
 * This function needs to be called to setup UART and other
 * OI peripherals
 *
 *
 */
void oi_init()
{
    timer_init();
    oi_uart_init();
    oi_uart_send_char(OI_OPCODE_START);
}

void oi_close()
{
    oi_setWheels(0, 0);
    oi_uart_send_char(OI_OPCODE_STOP);
}

/// Update all sensor and store in oi_t struct
void oi_update(uint8_t sensor_data) 
{

    // Query list of sensors
    oi_uart_send_char(OI_OPCODE_SENSORS);
    oi_uart_send_char(sensor_data);

    uint8_t sensorBuffer[SENSOR_PACKET_SIZE];
    // Read all the sensor data
    uint8_t i;
    for (i = 0; i < SENSOR_PACKET_SIZE; i++) {
        // read each sensor byte
        sensorBuffer[i] = oi_uart_receive();
    }

    // Parse the sensor data into the struct
    oi_parsePacket(sensor_data, sensorBuffer);

    timer_waitMillis(25); // reduces USART errors that occur when continuously
                          // transmitting/receiving min wait time=15ms
}

void oi_parsePacket(uint8_t sensor_data, uint8_t packet[])
{
    if (sensor_data & OI_SENSOR_PACKET_DISTANCE) {
        oi_distance_global.requestedVelocity = packet[0] | (packet[1] << 8);
        oi_distance_global.requestedRadius = packet[2] | (packet[3] << 8);
        oi_distance_global.requestedRightVelocity = packet[4] | (packet[5] << 8);
        oi_distance_global.requestedLeftVelocity = packet[6] | (packet[7] << 8);
        packet += 8;
    }

    if (sensor_data & OI_SENSOR_PACKET_IMU) {
        oi_imu_global.distance = packet[0] | (packet[1] << 8);
        oi_imu_global.angle = packet[2] | (packet[3] << 8);
        packet += 4;
    }

    if (sensor_data & OI_SENSOR_PACKET_CLIFT) {
        oi_cliff_global.cliffLeft = packet[0] & BIT0;
        oi_cliff_global.cliffFrontLeft = (packet[0] & BIT1) >> 1;
        oi_cliff_global.cliffFrontRight = (packet[0] & BIT2) >> 2;
        oi_cliff_global.cliffRight = (packet[0] & BIT3) >> 3;
        oi_cliff_global.cliffLeftSignal = packet[1] | (packet[2] << 8);
        oi_cliff_global.cliffFrontLeftSignal = packet[3] | (packet[4] << 8);
        oi_cliff_global.cliffFrontRightSignal = packet[5] | (packet[6] << 8);
        oi_cliff_global.cliffRightSignal = packet[7] | (packet[8] << 8);
        packet += 9;
    }

    if(sensor_data & OI_SENSOR_PACKET_BUMP) {
        oi_bump_global.bumpLeft = packet[0] & BIT0;
        oi_bump_global.bumpRight = (packet[0] & BIT1) >> 1;
        oi_bump_global.lightBumperRight = (packet[0] & BIT2) >> 2;
        oi_bump_global.lightBumperFrontRight = (packet[0] & BIT3) >> 3;
        oi_bump_global.lightBumperCenterRight = (packet[0] & BIT4) >> 4;
        oi_bump_global.lightBumperCenterLeft = (packet[0] & BIT5) >> 5;
        oi_bump_global.lightBumperFrontLeft = (packet[0] & BIT6) >> 6;
        oi_bump_global.lightBumperLeft = (packet[0] & BIT7) >> 7;
        oi_bump_global.lightBumpLeftSignal = packet[1] | (packet[2] << 8);
        oi_bump_global.lightBumpFrontLeftSignal = packet[3] | (packet[4] << 8);
        oi_bump_global.lightBumpCenterLeftSignal = packet[5] | (packet[6] << 8);
        oi_bump_global.lightBumpCenterRightSignal = packet[7] | (packet[8] << 8);
        oi_bump_global.lightBumpFrontRightSignal = packet[9] | (packet[10] << 8);
        oi_bump_global.lightBumpRightSignal = packet[11] | (packet[12] << 8);
        packet += 13;
    }

    if(sensor_data & OI_SENSOR_PACKET_INFRARED) {
        oi_infrared_global.infraredCharOmni = packet[0];
        oi_infrared_global.infraredCharLeft = packet[1];
        oi_infrared_global.infraredCharRight = packet[2];
        packet += 3;
    }

    if(sensor_data & OI_SENSOR_PACKET_BATTERY) {
        oi_battery_global.batteryVoltage = packet[0] | (packet[1] << 8);
        oi_battery_global.batteryCurrent = packet[2] | (packet[3] << 8);
        oi_battery_global.batteryTemperature = packet[4];
        oi_battery_global.batteryCharge = packet[5] | (packet[6] << 8);
        oi_battery_global.batteryCapacity = packet[7] | (packet[8] << 8);
        packet += 9;
    }

    if (sensor_data & OI_SENSOR_PACKET_MOTORS)
    {
        oi_motors_global.leftMotorCurrent = packet[0] | (packet[1] << 8);
        oi_motors_global.rightMotorCurrent = packet[2] | (packet[3] << 8);
        packet += 4;
    }
}



/// \brief Set direction and speed of the robot's wheels
/// \param linear velocity in mm/s values range from -500 -> 500 of right wheel
/// \param linear velocity in mm/s values range from -500 -> 500 of left wheel
void oi_setWheels(int16_t right_wheel, int16_t left_wheel)
{
    right_wheel = right_wheel * motor_cal_factor_R;
    left_wheel = left_wheel * motor_cal_factor_L;
    oi_uart_send_char(OI_OPCODE_DRIVE_WHEELS);
    oi_uart_send_char(right_wheel >> 8);
    oi_uart_send_char(right_wheel & 0xff);
    oi_uart_send_char(left_wheel >> 8);
    oi_uart_send_char(left_wheel & 0xff);
}

///	\brief Initialize UART3 for OI Communication and Debugging
///	internal function
void oi_uartInit(void)
{
    // Calculated Baudrate for 115200;
    uint16_t iBRD = 0x08; // BRD=SYSCLK/((ClkDiv)(BaudRate)), HSE=0 ClkDiv=16,
                          // BaudRate=115,200
    uint16_t fBRD =
        44; // Fractional remainder is 0.6805, DIVFRAC = (.6805)(64)+0.5 = 44

    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R2; // enable GPIO Port C

    SYSCTL_RCGCUART_R |= SYSCTL_RCGCUART_R4; // enable UART4

    GPIO_PORTC_AFSEL_R |= (BIT4 | BIT5); // Enable alternate function on PC6,PC7
    GPIO_PORTC_PCTL_R |=
        0x00110000; // Enable function 1 (UART Rx/Tx) on PC4,PC5
    GPIO_PORTC_DEN_R |= (BIT4 | BIT5); // Enable PC4,5 data
    GPIO_PORTC_DIR_R |= BIT5;          // Set pin direction to output on PC5
    GPIO_PORTC_DIR_R &= ~BIT4;         // Set pin direction to input on PC4

    UART4_CTL_R &= ~(UART_CTL_UARTEN); // Disable UART4 while we mess with it

    UART4_IBRD_R = iBRD;
    UART4_FBRD_R = fBRD;

    UART4_LCRH_R = UART_LCRH_WLEN_8; // 8 bit, 1 stop, no parity, no FIFO
    UART4_CC_R = UART_CC_CS_SYSCLK;  // Use System Clock
    UART4_CTL_R = UART_CTL_RXE | UART_CTL_TXE |
                  UART_CTL_UARTEN; // Enable Rx, Tx and UART module
}

/// transmit character
///	internal function
void oi_uart_send_char(char data)
{
    while ((UART4_FR_R & UART_FR_TXFF) != 0); // holds until no data in transmit buffer

    UART4_DR_R = data; // puts data in transmission buffer

    // For debugging
    // timer_waitMicros(1000);
}

char oi_uart_receive(void)
{
    static int count = 0;
    // uint32_t tempData; //used for error checking
    char data;

    while ((UART4_FR_R & UART_FR_RXFE))
        ; // wait here until data is recieved

    data = (char)(UART4_DR_R & 0xFF);

    count++;

    // ToDo: Implement error checking
    return data;
}

/// transmit character array
void oi_uart_send_str(const char *theData)
{
    while (*theData != '\0') {
        oi_uart_send_char(*theData);
        theData++;
    }
}

void oi_uart_send_buff(const uint8_t theData[], uint8_t theSize)
{
    int i;

    for (i = 0; i < theSize; i++) {
        oi_uart_send_char(theData[i]);
    }
}

/// initializes the user button to shut off OI
void oi_shutoff_init(void)
{
    // PF0 user switch - OI shut down
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R5; // enable clock to GPIO F
    GPIO_PORTF_LOCK_R = 0x4C4F434B;          // unlock PF0
    GPIO_PORTF_CR_R |= 0x01;   // allow writes PF0 DEN to be commited
    GPIO_PORTF_DEN_R |= BIT0;  // enable digital on pin 0
    GPIO_PORTF_DIR_R |= ~BIT0; // set pin 0 to input
    GPIO_PORTF_IBE_R |= BIT0;  // both edges can trigger
    GPIO_PORTF_IEV_R |= BIT0;  // enable rising edge trigger
    GPIO_PORTF_ICR_R |= BIT0;  // clear interrupt if there is already one
    GPIO_PORTF_IM_R |= BIT0;   // unmask interrupt

    NVIC_EN0_R |= 0x40000000;              // enable IRQ by setting bit 30
    IntRegister(INT_GPIOF, GPIOF_Handler); // tell cpu to use ISR handler for
                                           // GPIOF
    IntMasterEnable();                     // enable global interrupts
}

void GPIOF_Handler(void)
{
    if (GPIO_PORTF_RIS_R & BIT0) {
        // shutoff button was pressed, turn off OI
        oi_close();

        GPIO_PORTF_ICR_R |= BIT0; // clear interrupt
    }
}

/**
 * Get the moved degrees from the previous call of oi_update
 * @author Isaac Rex
 *
 * @param self oi sensor
 */
static double oi_getDegrees()
{
    return oi_getRadians() * 180.00 / M_PI;
}

/**
 * @brief Get the moved radians from the previous call of oi_update
 * @author Isaac Rex
 *
 * @param self Sensor data pointer
 * @return double number of radians turned since last call of oi_update
 */
static double oi_getRadians()
{
    static int first_pass = 1;
    static int prevLeft = 0;
    static int prevRight = 0;

    if ((oi_distance_global.leftEncoderCount == prevLeft) &&
        (oi_distance_global.rightEncoderCount == prevRight)) {
        prevLeft = oi_distance_global.leftEncoderCount;
        prevRight = oi_distance_global.rightEncoderCount;
        return 0;
    }
    // ignore the first run, such that we do not have prevLeft or right=0, this
    // would give a very large degree moved.
    else if (first_pass) {
        // Gets processed durint oi_init()
        prevLeft = oi_distance_global.leftEncoderCount;
        prevRight = oi_distance_global.rightEncoderCount;
        first_pass = 0;
        return 0;
    }

    // get distance moved in mm for the left and right wheel
    // equation: ticks * (1/508.8)*72pi
    int16_t leftEncoderDiff = oi_distance_global.leftEncoderCount - prevLeft;
    int16_t rightEncoderDiff = oi_distance_global.rightEncoderCount - prevRight;
    // 508.8 encoder ticks per wheel revolution, wheel is 72Ï€ mm diameter
    double distLeft = (leftEncoderDiff) * (72.00 * M_PI / 508.8);
    double distRight = (rightEncoderDiff) * (72.00 * M_PI / 508.8);
    prevLeft = oi_distance_global.leftEncoderCount;
    prevRight = oi_distance_global.rightEncoderCount;

    // Radians = (distanceRight - distanceLeft) / wheel-base (per datatsheet)
    double radians = (distRight - distLeft) / 235.00;
    return (radians);
}

/**
 * @brief Returns the average distance traveled by each wheel since the last
 * call to oi_update
 * @author Isaac Rex
 *
 * @param self oi sensor
 * @return double average distance travled by each wheel since last call to oi_update()
 */
static double oi_getDistance()
{
    static int prevLeft = 0;
    static int prevRight = 0;

    // get distance moved in mm for the left and right wheel
    // equation: ticks * (1/508.8)*72pi
    // update the previous values to be correct
    int16_t leftEncoderDiff = oi_distance_global.leftEncoderCount - prevLeft;
    int16_t rightEncoderDiff = oi_distance_global.rightEncoderCount - prevRight;
    double distLeft = (leftEncoderDiff) * (72 * M_PI / 508.8);
    double distRight = (rightEncoderDiff) * (72 * M_PI / 508.8);
    prevLeft = oi_distance_global.leftEncoderCount;
    prevRight = oi_distance_global.rightEncoderCount;

    // Total distance is average of both wheels' distance
    return (distLeft + distRight) / 2.00;
}

/**
 * @brief Sets the calibration factor for each of the motors. Defualt is 1
 * @author Isaac Rex
 *
 * @param left left motor calibration factor
 * @param right right motor calibration factor
 */
void oi_setMotorCalibration(double left, double right)
{
    motor_cal_factor_L = left;
    motor_cal_factor_R = right;
}

/**
 * @brief Returns the calibration factor set for the left motor.
 * @author Isaac Rex
 *
 * @return double left motor calibration factor
 */
double oi_getMotorCalibrationLeft(void) { return motor_cal_factor_L; }

/**
 * @brief Returns the calibration factor set for the right motor.
 * @author Isaac Rex
 *
 * @return double right motor calibration factor
 */
double oi_getMotorCalibrationRight(void) { return motor_cal_factor_R; }
