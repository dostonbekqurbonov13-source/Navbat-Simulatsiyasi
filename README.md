# Qabulxona navbati simulyatori

Poliklinika navbatining C++ modeli: bemorlar vaqt bo'yicha keladi, shifokor har biriga vaqt sarflaydi,
dastur har bir bemorning, o'rtacha va eng uzoq kutishni hisoblaydi.

## Ishga tushirish
CLion: papkani oching (File > Open) va Run tugmasini bosing.
Terminal: `g++ -std=c++14 main.cpp -o qabulxona && ./qabulxona`

## Namuna natija (Ali 0, Vali 1, Sobir 2; xizmat 3 daqiqa; 1 shifokor)
    t=0: Ali qabulga kirdi, kutdi: 0
    t=3: Vali qabulga kirdi, kutdi: 2
    t=6: Sobir qabulga kirdi, kutdi: 4
    O'rtacha kutish: 2 daqiqa
    Eng uzoq kutish: 4 daqiqa (Sobir)
    Jami xizmat ko'rsatilgan bemorlar: 3

## Tajriba natijalari
| Shifokor | Xizmat (daq) | O'rtacha kutish | Eng uzoq kutish |
|---|---|---|---|
| 1 | 2 | 1.00 | 2 |
| 1 | 3 | 2.00 | 4 |
| 1 | 5 | 4.00 | 8 |
| 2 | 2 | 0.00 | 0 |
| 2 | 3 | 0.33 | 1 |
| 2 | 5 | 1.00 | 3 |

## Nima uchun navbat (FIFO)?
Poliklinikada birinchi kelgan bemor birinchi qabul qilinishi kerak. `std::queue` aynan shunday ishlaydi:
`push` oxiriga qo'shadi, `front` va `pop` boshidagini oladi. Imtiyozli bemorlar uchun alohida ikkinchi navbat bor.

## Nimani o'rgandim
Navbat (FIFO), struct va vector, diskret vaqt simulyatsiyasi, statistika hisoblash, CSV faylga yozish.

## Keyingi reja
Natijalarni grafikda chizish yoki Telegram bot qo'shish.



## ESP32 simulyatsiyasi
Wokwi: https://wokwi.com/projects/483358092589534209
