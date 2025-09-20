#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "pico/util/datetime.h"

#define DS3231_ADDR 0x68
#define DS3231_REG_TIME 0x00
#define I2C_SDA_PIN 2
#define I2C_SCL_PIN 3

#define IN1_PIN 18
#define IN2_PIN 19
#define IN3_PIN 20
#define IN4_PIN 4

#define REVOLUCOES_MOTOR 1 

const int HORARIOS_ALIMENTACAO[][2] = {
    { 9, 0},   
    {13, 59},  
    {18, 15},  
    {21, 30}   
};
const int NUM_HORARIOS = sizeof(HORARIOS_ALIMENTACAO) / sizeof(HORARIOS_ALIMENTACAO[0]);

bool evento_ocorrido[4] = {false, false, false, false}; 

// FUNÇÕES DE CONVERSÃO RTC

uint8_t dec_to_bcd(uint8_t val) {
    return (val / 10 * 16) + (val % 10);
}

uint8_t bcd_to_dec(uint8_t val) {
    return (val / 16 * 10) + (val % 16);
}

void set_ds3231(const datetime_t *t) {
    uint8_t buf[8];
    buf[0] = DS3231_REG_TIME;
    buf[1] = dec_to_bcd(t->sec);
    buf[2] = dec_to_bcd(t->min);
    buf[3] = dec_to_bcd(t->hour);
    buf[4] = dec_to_bcd(t->dotw);
    buf[5] = dec_to_bcd(t->day);
    buf[6] = dec_to_bcd(t->month);
    buf[7] = dec_to_bcd(t->year % 100);

    i2c_write_blocking(i2c1, DS3231_ADDR, buf, 8, false);
}

void read_ds3231(datetime_t *t) {
    uint8_t buffer[7];
    uint8_t reg_addr = DS3231_REG_TIME;

    i2c_write_blocking(i2c1, DS3231_ADDR, &reg_addr, 1, true);
    i2c_read_blocking(i2c1, DS3231_ADDR, buffer, 7, false);

    t->sec = bcd_to_dec(buffer[0]);
    t->min = bcd_to_dec(buffer[1]);
    t->hour = bcd_to_dec(buffer[2]);
    t->dotw = bcd_to_dec(buffer[3]);
    t->day = bcd_to_dec(buffer[4]);
    t->month = bcd_to_dec(buffer[5]);
    t->year = bcd_to_dec(buffer[6]) + 2000;
}

// FUNÇÕES DO MOTOR DE PASSO

const int half_step_sequence[8][4] = {
    {1, 0, 0, 0},
    {1, 1, 0, 0},
    {0, 1, 0, 0},
    {0, 1, 1, 0},
    {0, 0, 1, 0},
    {0, 0, 1, 1},
    {0, 0, 0, 1},
    {1, 0, 0, 1}
};

void move_step(int step_index) {
    gpio_put(IN1_PIN, half_step_sequence[step_index][0]);
    gpio_put(IN2_PIN, half_step_sequence[step_index][1]);
    gpio_put(IN3_PIN, half_step_sequence[step_index][2]);
    gpio_put(IN4_PIN, half_step_sequence[step_index][3]);
}

//função para fazer o motor girar um certo número de revoluções
void rotate_motor(int revolutions, bool clockwise) {
    const int steps_per_revolution = 4096;
    int total_steps = revolutions * steps_per_revolution;
    int current_step_index = 0;
    
    printf("acionando motor: %d voltas...\n", revolutions);

    for (int i = 0; i < total_steps; i++) {
        if (clockwise) {
            current_step_index = (current_step_index + 1) % 8;
        } else {
            current_step_index = (current_step_index - 1 + 8) % 8;
        }

        move_step(current_step_index);
        sleep_us(1000);
    }
    
    // desliga todas as bobinas apos a rotacao para economizar energia
    move_step(-1); 
    gpio_put(IN1_PIN, 0);
    gpio_put(IN2_PIN, 0);
    gpio_put(IN3_PIN, 0);
    gpio_put(IN4_PIN, 0);

    printf("motor desligado.\n");
}


int main() {
    stdio_init_all();
    sleep_ms(2000);
    printf("sistema comedouro inteligente iniciado.\n");

    i2c_init(i2c1, 400 * 1000);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    gpio_init(IN1_PIN);
    gpio_set_dir(IN1_PIN, GPIO_OUT);
    gpio_init(IN2_PIN);
    gpio_set_dir(IN2_PIN, GPIO_OUT);
    gpio_init(IN3_PIN);
    gpio_set_dir(IN3_PIN, GPIO_OUT);
    gpio_init(IN4_PIN);
    gpio_set_dir(IN4_PIN, GPIO_OUT);
    
    datetime_t t;
    
    // configuração de data e hora atual
    /*
    printf("configurando a data e hora do rtc...\n");
    t.year = 2025;
    t.month = 9;
    t.day = 20;
    t.dotw = 7; 
    t.hour = 13;
    t.min = 44; 
    t.sec = 0;
    set_ds3231(&t);
    printf("configuracao concluida.\n");
    sleep_ms(1000);
    */

    while (true) {
        read_ds3231(&t);

        printf("data e hora: %04d-%02d-%02d %02d:%02d:%02d\n", t.year, t.month, t.day, t.hour, t.min, t.sec);

        for (int i = 0; i < NUM_HORARIOS; i++) {
            int hora_alvo = HORARIOS_ALIMENTACAO[i][0];
            int minuto_alvo = HORARIOS_ALIMENTACAO[i][1];

            if (t.hour == hora_alvo && t.min == minuto_alvo && t.sec == 0 && !evento_ocorrido[i]) {
                printf(">>> hora agendada (%02d:%02d) atingida! acionando comedouro...\n", hora_alvo, minuto_alvo);
                
                rotate_motor(REVOLUCOES_MOTOR, true);
                
                evento_ocorrido[i] = true; 
            }
            
            if (t.min != minuto_alvo && evento_ocorrido[i]) {
                evento_ocorrido[i] = false;
            }
        }

        sleep_ms(1000); 
    }

    return 0;
}