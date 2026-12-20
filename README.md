# Kafe Sipariş Çizelgeleme Simülatörü (C)

UYB207 İşletim Sistemleri – Final Projesi

Barista = CPU, sipariş = süreç, hazırlama süresi = burst time. FCFS, kesmesiz SJF ve Round Robin algoritmalarını aynı sipariş listesi üzerinde çalıştırıp Gantt şeması, bekleme/teslim süreleri ve sipariş geçişi sayısını karşılaştırır.

## Derleme ve çalıştırma
```bash
gcc -Wall -Wextra -O2 -o kafe_sim kafe_sim.c
./kafe_sim          # hazır örnek siparişler
./kafe_sim -i       # siparişleri klavyeden gir
./kafe_sim -q 4     # Round Robin quantum = 4 dk
```

## Ekran görüntüsü
![Simülasyon](screenshot.png)
