/*
 * open_interface.c
 *
 *  Created on: 
 *      Author: 
 */


/*
 * Open Interface
 *
 *  Created on: 
 *      Author: 
 */

#include "open_interface.h"

volatile bool g_spi_data_ready = false;
volatile uint8_t g_spi_rx_byte = 0;
uint8_t hazardDetected = 0;


/* ══════════════════════════════════════════════════════════════════════
 *  Physical Constants
 * ══════════════════════════════════════════════════════════════════════ */

static const float WHEEL_DIAMETER_MM = 96.0f;
//static const float DT = 0.100f;                    /* 100 ms TIM6 period     */
static const float COUNTS_PER_REV = 537.6f; /* 7 CPR × 4 × 19.2 gear */
//static const float RPM_PER_CPS = 60.0f / 537.6f;
static const float WHEEL_BASE_MM = 392.0f;

void oi_init(){
    spi_master_init();
    oi_STM_Interrupt_EN();
    // Ensure CS starts deselected (High)
    spi_cs_deselect();
}

void oi_update(oi_packet_t *packet){
    uint8_t rx_buf[ALL_SENSOR_PACKET_SIZE];

    spi_cs_select();       // pull select low
    spi_transfer(OI_SENSOR_ALL); // Send opcode for all sensors
    spi_cs_deselect();
    
    simple_delay(1000); 

    spi_cs_select();
    spi_receive_bytes(rx_buf, ALL_SENSOR_PACKET_SIZE);
    spi_cs_deselect();     // select high

    parse_sensor_data(packet, rx_buf, OI_SENSOR_ALL);

}

void oi_setWheels(int16_t left_motor_mms, int16_t right_motor_mms) {
    spi_cs_select();
    spi_transfer(OI_OPCODE_DRIVE_WHEELS);

    simple_delay(1000);
    spi_transfer((uint16_t)right_motor_mms >> 8);   // high byte
    spi_transfer(right_motor_mms & 0xFF);            // low byte

    spi_transfer((uint16_t)left_motor_mms >> 8);
    spi_transfer(left_motor_mms & 0xFF);
    
    spi_cs_deselect();
}


//Updates the specific packet or group that's passed as an argument
void oi_update_packet(oi_packet_t *packet, uint8_t packet_type){
    int packet_size = 0;
    if(packet_type == OI_SENSOR_DISTANCE || packet_type == OI_SENSOR_DISTANCE_HAZARD 
        || packet_type == OI_SENSOR_DISTANCE_IMU || packet_type == OI_SENSOR_DISTANCE_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_ALL 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR){
        packet_size += DISTANCE_PACKET_SIZE;
    } 
    if (packet_type == OI_SENSOR_IMU || packet_type == OI_SENSOR_IMU_HAZARD 
        || packet_type == OI_SENSOR_IMU_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR 
        || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR 
        || packet_type == OI_SENSOR_ALL){
        packet_size += IMU_PACKET_SIZE;
    } 
    if (packet_type == OI_SENSOR_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD 
        || packet_type == OI_SENSOR_DISTANCE_HAZARD || packet_type == OI_SENSOR_HAZARD_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_ALL){
        packet_size += HAZARD_PACKET_SIZE;
    }
     if (packet_type == OI_SENSOR_MOTOR || packet_type == OI_SENSOR_IMU_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_MOTOR || packet_type == OI_SENSOR_HAZARD_MOTOR 
        || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_HAZARD_MOTOR || packet_type == OI_SENSOR_ALL){
        packet_size += MOTOR_PACKET_SIZE;
        
    }
    if (packet_type == OI_SENSOR_BATTERY || packet_type == OI_SENSOR_ALL){
        packet_size += BATTERY_PACKET_SIZE;
    }

    if( packet_size == 0){
        //Invalid packet type
        return;
    }

    uint8_t rx_buf[OI_SENSOR_ALL];

    spi_cs_select();       // pull select low
    spi_transfer(packet_type); // Send opcode for all sensors
    spi_cs_deselect();     // select high

    simple_delay(500);
    
    spi_cs_select();       // pull select low
    spi_receive_bytes(rx_buf, packet_size);
    spi_cs_deselect();     // select high

    parse_sensor_data(packet, rx_buf, packet_type);
    
}

void parse_sensor_data(oi_packet_t *packet, uint8_t *buf, uint8_t packet_type){
    if(packet_type == OI_SENSOR_DISTANCE || packet_type == OI_SENSOR_DISTANCE_HAZARD 
        || packet_type == OI_SENSOR_DISTANCE_IMU || packet_type == OI_SENSOR_DISTANCE_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_ALL 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR){
        packet->left_encoder = (uint16_t) (buf[1] << 8 | buf[0]); //I think this is correct. Need to verify
        packet->right_encoder = (uint16_t) (buf[3] << 8 | buf[2]); //I think this is correct. Need to verify
        packet->target_vel_L = (int16_t) (buf[4] << 8 | buf[5]); //I think this is correct. Need to verify
        packet->actual_vel_L = (int16_t) (buf[6] << 8 | buf[7]); //I think this is correct. Need to verify
        packet->target_vel_R = (int16_t) (buf[8] << 8 | buf[9]); //I think this is correct. Need to verify
        packet->actual_vel_R = (int16_t) (buf[10] << 8 | buf[11]); //I think this is correct. Need to verify
        buf+=DISTANCE_PACKET_SIZE;
    } 
    if (packet_type == OI_SENSOR_MOTOR || packet_type == OI_SENSOR_IMU_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_MOTOR || packet_type == OI_SENSOR_HAZARD_MOTOR 
        || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_HAZARD_MOTOR || packet_type == OI_SENSOR_ALL){
        packet->pwm_L = (uint16_t) (buf[0] << 8 | buf[1]); //I think this is correct. Need to verify
        packet->pwm_R = (uint16_t) (buf[2] << 8 | buf[3]); //I think this is correct. Need to verify
        packet->integral_L = (int16_t) (buf[4] << 8 | buf[5]); //I think this is correct. Need to verify
        packet->integral_R = (int16_t) (buf[6] << 8 | buf[7]); //I think this is correct. Need to verify
        buf+=MOTOR_PACKET_SIZE;
    }
    if (packet_type == OI_SENSOR_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD 
        || packet_type == OI_SENSOR_DISTANCE_HAZARD || packet_type == OI_SENSOR_HAZARD_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_ALL){
        packet->bump_L = buf[0];
        packet->bump_R = buf[1];
        packet->cliff_left = buf[2];
        packet->cliff_right = buf[3];
        buf+=HAZARD_PACKET_SIZE;
    }
    if (packet_type == OI_SENSOR_IMU || packet_type == OI_SENSOR_IMU_HAZARD 
        || packet_type == OI_SENSOR_IMU_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU 
        || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD || packet_type == OI_SENSOR_DISTANCE_IMU_MOTOR 
        || packet_type == OI_SENSOR_IMU_HAZARD_MOTOR || packet_type == OI_SENSOR_DISTANCE_IMU_HAZARD_MOTOR 
        || packet_type == OI_SENSOR_ALL){
        packet->IMU_Distance = (uint16_t) (buf[0] << 8 | buf[1]); //I think this is correct. Need to verify
        packet->IMU_Angle = (uint16_t) (buf[2] << 8 | buf[3]); //I think this is correct. Need to verify
        buf+=IMU_PACKET_SIZE;
    } 
    if (packet_type == OI_SENSOR_BATTERY || packet_type == OI_SENSOR_ALL){
        packet->battery_voltage = (uint16_t) (buf[0] << 8 | buf[1]); //I think this is correct. Need to verify
        buf+=BATTERY_PACKET_SIZE;
    }
}


void oi_STM_Interrupt_EN(void){
SYSCTL_RCGCGPIO_R |= BIT2;                  // enable clock to GPIO Port C
while ((SYSCTL_PRGPIO_R & BIT2) == 0) {};
GPIO_PORTC_DEN_R    |= BIT7;                // digital enable PC7
GPIO_PORTC_DIR_R    &= ~BIT7;               // set PC7 as input
GPIO_PORTC_PUR_R    &= ~BIT7;                // disable pull-up resistor on PC7

//Port C Interrupt Setup
GPIO_PORTC_IM_R     &= ~BIT7;              // mask PC7 interrupt while configuring
GPIO_PORTC_IS_R     &= ~BIT7;              // edge-sensitive (not level)
GPIO_PORTC_IBE_R    &= ~BIT7;              // interrupt controlled by IEV (not both edges)
GPIO_PORTC_IEV_R    |= BIT7;              // trigger on rising edge
GPIO_PORTC_ICR_R    |=  BIT7;              // clear any prior interrupt flag
GPIO_PORTC_IM_R     |=  BIT7;              // unmask PC7 interrupt

//NVIC Setup for Port C (IRQ #2)
NVIC_PRI0_R = (NVIC_PRI0_R & 0xFF0FFFFF) | 0x00200000; // set priority 1 (bits 21-23)
NVIC_EN0_R  |= BIT2;                        // enable IRQ 2 (GPIO Port C)

//Register Handler and Enable Interrupts
IntRegister(INT_GPIOC, GPIOC_Handler);
IntMasterEnable();
}

void GPIOC_Handler(void) {
    if (GPIO_PORTC_MIS_R & BIT7) {       // confirm PC7 triggered
        hazardDetected = 0x01;
        GPIO_PORTC_ICR_R |= BIT7;        // clear the interrupt flag
       
    }
}

void spi_master_init(void) {
    // 1. Enable Clocks
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R0; // Enable clock to GPIOA
    SYSCTL_RCGCSSI_R  |= SYSCTL_RCGCSSI_R0;  // Enable clock to SSI0

    // Wait for the clocks to be ready
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0) == 0) {};
    while ((SYSCTL_PRSSI_R  & SYSCTL_PRSSI_R0)  == 0) {};

    // 2. Configure GPIO Pins (CHANGED for Manual CS)
    // PA2 (CLK), PA4 (RX), PA5 (TX) use afsel
    GPIO_PORTA_AFSEL_R |= (1 << 5) | (1 << 4) | (1 << 2);
    GPIO_PORTA_DEN_R   |= (1 << 5) | (1 << 4) | (1 << 2);

    // Configure PCTL for PA2, PA4, PA5 (SSI0)
    // Clear the nibbles for pins 2,4,5 and set them to 2
    GPIO_PORTA_PCTL_R  &= ~0x00FF0F00;
    GPIO_PORTA_PCTL_R  |=  0x00220200;

    // PA3 (CS) SETUP
    GPIO_PORTA_DEN_R   |= (1 << 3);
    GPIO_PORTA_DIR_R   |= (1 << 3); // Output
    GPIO_PORTA_DATA_R  |= (1 << 3); // Initialize High

    // 3. Configure SSI0
    SSI0_CR1_R = 0; // Disable SSI0

    // Clear MS bit for Master
    SSI0_CR1_R &= ~SSI_CR1_MS;

    // Set Clock Prescale
    // System Clock (16MHz) / 4 = 4 MHz
    SSI0_CC_R = 0;
    SSI0_CPSR_R = 4    ;

    //Mode 0 (SPO=0, SPH=0), 8-bit data
    SSI0_CR0_R = (0 << 8) | SSI_CR0_FRF_MOTO | SSI_CR0_DSS_8;

    SSI0_CR1_R |= SSI_CR1_SSE; // Enable SSI0
}

uint8_t spi_transfer(uint8_t data) {
    // Drain FIFO
    while ((SSI0_SR_R & SSI_SR_RNE) != 0) {
        volatile uint32_t junk = SSI0_DR_R;
    }

    // Wait until TX FIFO is not full
    while ((SSI0_SR_R & SSI_SR_TNF) == 0) {};

    // Send Data
    SSI0_DR_R = data;

    // Wait until the SSI is not busy
    while ((SSI0_SR_R & SSI_SR_BSY) != 0) {};

    // Read new data
    return (uint8_t)(SSI0_DR_R & 0xFF);
}

void spi_receive_bytes(uint8_t *buf, uint8_t len) {
    uint8_t i = 0;
    for (i = 0; i < len; i++) {
        buf[i] = spi_transfer(0x00);
    }
}

// Pull CS Low to start communication
void spi_cs_select(void) {
    GPIO_PORTA_DATA_R &= ~(1 << 3);
}

// Push CS High to stop communication
void spi_cs_deselect(void) {
    GPIO_PORTA_DATA_R |= (1 << 3);
}

void simple_delay(uint32_t count) {
    volatile uint32_t i;
    for (i = 0; i < count; i++);
}

/**
 * @brief Returns the average distance traveled by each wheel since the last
 * call to oi_update
 * @author Isaac Rex
 *
 * @param self oi sensor
 * @return double average distance travled by each wheel since last call to oi_update()
 */
double oi_distance_encoder(oi_packet_t *self, int reset)
{
    static int first_pass = 1;
    static uint16_t prevLeft = 0;
    static uint16_t prevRight = 0;

    if (reset)
    {
        first_pass = 1;
        prevLeft = 0;
        prevRight = 0;
        return 0.0;
    }


    if (first_pass)
    {
        prevLeft = self->left_encoder;
        prevRight = self->right_encoder;
        first_pass = 0;
        return 0.0;
    }

    const int32_t max_count = 65536;
    const int32_t threshold = max_count / 2;  // 32768

    int32_t leftEncoderDiff  = (int32_t)self->left_encoder  - (int32_t)prevLeft;
    int32_t rightEncoderDiff = (int32_t)self->right_encoder - (int32_t)prevRight;

    if (leftEncoderDiff  < -threshold) leftEncoderDiff  += max_count;
    if (leftEncoderDiff  >  threshold) leftEncoderDiff  -= max_count;

    if (rightEncoderDiff < -threshold) rightEncoderDiff += max_count;
    if (rightEncoderDiff >  threshold) rightEncoderDiff -= max_count;

    prevLeft  = self->left_encoder;
    prevRight = self->right_encoder;

    double distLeft  =  (double)leftEncoderDiff  * (WHEEL_DIAMETER_MM * M_PI / COUNTS_PER_REV);
    double distRight = -(double)rightEncoderDiff  * (WHEEL_DIAMETER_MM * M_PI / COUNTS_PER_REV);
    
    return (distLeft + distRight) / 2.0;
}


double oi_radians_encoder(oi_packet_t *packet, int reset)
{
    static int first_pass = 1;
    static uint16_t prevLeft = 0;
    static uint16_t prevRight = 0;

    if (reset)
    {
        first_pass = 1;
        prevLeft = 0;
        prevRight = 0;
        return 0.0;
    }


    // First call initialization
    if (first_pass)
    {
        prevLeft = packet->left_encoder;
        prevRight = packet->right_encoder;
        first_pass = 0;
        return 0.0;
    }

    if ((packet->left_encoder == prevLeft) &&
        (packet->right_encoder == prevRight))
    {
        return 0.0;
    }


    const int32_t max_count = 65536;
    const int32_t threshold = max_count / 2;  // 32768

    int32_t leftEncoderDiff  = (int32_t)packet->left_encoder  - (int32_t)prevLeft;
    int32_t rightEncoderDiff = (int32_t)packet->right_encoder - (int32_t)prevRight;

    if (leftEncoderDiff  < -threshold) leftEncoderDiff  += max_count;
    if (leftEncoderDiff  >  threshold) leftEncoderDiff  -= max_count;

    if (rightEncoderDiff < -threshold) rightEncoderDiff += max_count;
    if (rightEncoderDiff >  threshold) rightEncoderDiff -= max_count;

    prevLeft  = packet->left_encoder;
    prevRight = packet->right_encoder;

    double distLeft  =  (double)leftEncoderDiff  * (WHEEL_DIAMETER_MM * M_PI / COUNTS_PER_REV);
    double distRight = -(double)rightEncoderDiff  * (WHEEL_DIAMETER_MM * M_PI / COUNTS_PER_REV);
    double radians = (distRight-distLeft) / WHEEL_BASE_MM;

    return radians;
}

double oi_degrees_encoder(oi_packet_t *packet, int reset)
{
    return oi_radians_encoder(packet, reset) * 180.00 / M_PI;
    
}
