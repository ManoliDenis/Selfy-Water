from machine import Pin, ADC
from time import sleep

releu = Pin(14, Pin.OUT, value=1)  # 1 = oprit
sol = ADC(26)
lumina = ADC(27)

PRAG_SOL = 40000      # peste = uscat
PRAG_LUMINA = 2000   # peste = lumina
POMPA_ACTIVA = True  # True dupa calibrare

try:
    while True:
        s = sol.read_u16()
        l = lumina.read_u16()
        uscat = s > PRAG_SOL
        e_lumina = l < PRAG_LUMINA
        print("sol:", s, "uscat" if uscat else "umed",
              "| lumina:", l, "zi" if e_lumina else "noapte")

        if POMPA_ACTIVA and uscat and e_lumina:
            releu.value(0)
            sleep(2)
            releu.value(1)
            sleep(10)  # apa sa intre in pamant

        sleep(1)
finally:
    releu.value(1)