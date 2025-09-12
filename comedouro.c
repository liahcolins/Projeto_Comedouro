#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "pico/util/datetime.h"

#define DS3231_ADDR 0x68
#define DS3231_REG_TIME 0x00
#define I2C_SDA_PIN 2
#define I2C_SCL_PIN 3

#define LED_PIN 11

//decimal para bcd
uint8_t dec_to_bcd(uint8_t val) {
    return (val / 10 * 16) + (val % 10);
}

//bcd para decimal
uint8_t bcd_to_dec(uint8_t val) {
    return (val / 16 * 10) + (val % 16);
}

//função para configurar a data e a hora no DS3231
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

//função para ler a data e a hora do DS3231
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

int main() {
    stdio_init_all();
    sleep_ms(2000); 
    printf("Sistema de agendamento com RTC iniciado.\n");

    i2c_init(i2c1, 400 * 1000); // 400 kHz
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, 0); 

    //estrutura para a data e hora
    datetime_t t;

    //configuração de data e hora atual
    /*
    printf("Configurando a data e hora do RTC\n");
    t.year = 2025;
    t.month = 9;
    t.day = 12;
    t.dotw = 5;
    t.hour = 18;
    t.min = 39;
    t.sec = 50;
    set_ds3231(&t);
    printf("Configuracao concluida\n");
    sleep_ms(1000);
    */

    bool evento_ocorrido = false;

    while (true) {
        read_ds3231(&t);

        printf("Data e Hora: %04d-%02d-%02d %02d:%02d:%02d\n", t.year, t.month, t.day, t.hour, t.min, t.sec);

        //lógica para ligar o LED no horário desejado
        if (t.hour == 18 && t.min == 55 && !evento_ocorrido) {
            printf("Hora de ligar o LED! Agendamento acionado.\n");
            gpio_put(LED_PIN, 1);
            sleep_ms(3000); 
            gpio_put(LED_PIN, 0); 
            evento_ocorrido = true; 
        }

        //reseta a flag para um novo evento no proximo minuto
        if (t.min != 55) {
            evento_ocorrido = false;
        }

        sleep_ms(1000);
    }

    return 0;
}
