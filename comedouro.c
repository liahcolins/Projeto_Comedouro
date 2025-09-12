#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "pico/util/datetime.h"

// Endereço I2C do módulo DS3231
#define DS3231_ADDR 0x68

// Registros de tempo e data do DS3231
#define DS3231_REG_TIME 0x00
#define DS3231_REG_CONTROL 0x0E

// Pinos I2C
#define I2C_SDA_PIN 2
#define I2C_SCL_PIN 3

// Função para converter decimal para BCD (Binary-Coded Decimal)
uint8_t dec_to_bcd(uint8_t val) {
    return (val / 10 * 16) + (val % 10);
}

// Função para converter BCD para decimal
uint8_t bcd_to_dec(uint8_t val) {
    return (val / 16 * 10) + (val % 16);
}

// Função para configurar a data e a hora no DS3231
void set_ds3231(const datetime_t *t) {
    uint8_t buf[8];
    buf[0] = DS3231_REG_TIME;
    buf[1] = dec_to_bcd(t->sec);
    buf[2] = dec_to_bcd(t->min);
    buf[3] = dec_to_bcd(t->hour);
    buf[4] = dec_to_bcd(t->dotw); // Dia da semana (1-7)
    buf[5] = dec_to_bcd(t->day);
    buf[6] = dec_to_bcd(t->month);
    buf[7] = dec_to_bcd(t->year % 100);

    i2c_write_blocking(i2c1, DS3231_ADDR, buf, 8, false);
}

// Função para ler a data e a hora do DS3231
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
    sleep_ms(2000); // Aguarda para o terminal inicializar
    printf("Iniciando comunicacao com o RTC DS3231...\n");

    // Inicializa a comunicação I2C1
    i2c_init(i2c1, 400 * 1000); // 400 kHz
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    // Estrutura para a data e hora
    datetime_t t;

    // === Descomente este bloco para CONFIGURAR a hora e data ===
   
    printf("Configurando a data e hora do RTC...\n");
    t.year = 2025;
    t.month = 9;
    t.day = 12;
    t.dotw = 6; // 1-7, 1 = Domingo, 4 = Quinta-feira
    t.hour = 17;
    t.min = 19;
    t.sec = 0;
    set_ds3231(&t);
    printf("Configuracao concluida.\n");
    sleep_ms(1000);
  

    while (true) {
        // Lê a hora e a data do RTC
        read_ds3231(&t);

        // Imprime a data e a hora no formato YYYY-MM-DD HH:MM:SS
        printf("Data e Hora: %04d-%02d-%02d %02d:%02d:%02d\n", t.year, t.month, t.day, t.hour, t.min, t.sec);

        sleep_ms(1000); // Espera 1 segundo para ler novamente
    }

    return 0;
}
