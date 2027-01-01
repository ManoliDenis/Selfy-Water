from machine import Pin, ADC
from time import sleep


water = ADC(28)

water_low = 200
water_high = 21383.65

training_ticks = 100
current_ticks = 0

cummulative_sum = 0


try:
    while current_ticks <= training_ticks:
        s = water.read_u16()
        cummulative_sum = cummulative_sum + s
        print("water:", s)
        current_ticks = current_ticks + 1
        sleep(1)
finally:
    print("Cummulative_mean:", cummulative_sum*1.0/training_ticks)
    print("Valeleu")
