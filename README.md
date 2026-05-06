# Embedded Node – Indoor Air Quality Monitor với ML trên Renesas RA6M5

## Tổng quan

Dự án này triển khai một **embedded node giám sát chất lượng không khí trong nhà (IAQ)** chạy trên vi điều khiển **Renesas RA6M5 (Cortex-M33 @ 200 MHz)**. Node đọc dữ liệu từ hai cảm biến qua I²C, thực hiện **inference trực tiếp trên MCU** bằng mô hình Decision Tree đã được export sang C, và truyền kết quả qua UART.

```
┌─────────────────────────────────────────────────────────┐
│                     Renesas RA6M5                       │
│                                                         │
│  HS300x ──I²C──► Temp / Humidity                        │
│  ZMOD4410 ─I²C──► IAQ / TVOC / eCO2 / EtOH / Rel       │
│                        │                               │
│                   Decision Tree                         │
│                  score() – C inline                     │
│                        │                               │
│              UART (SCI3) @ 115200 baud                  │
│                        │                               │
└────────────────────────┼────────────────────────────────┘
                         ▼
              PC / Gateway (Hercules / UART)
```

---

## Phần cứng

| Thành phần | Chi tiết |
|------------|----------|
| MCU | Renesas RA6M5 – Cortex-M33 @ 200 MHz, 512 KB SRAM, 2 MB Flash |
| Cảm biến nhiệt độ & độ ẩm | HS300x (I²C) |
| Cảm biến khí | ZMOD4410 – IAQ 2nd Gen (I²C, Mode 3) |
| Giao tiếp PC | SCI3 UART – P707 (TXD), P706 (RXD) |
| IDE | e2 studio + Renesas FSP |

---

## Cấu hình UART (SCI3)

| Thông số | Giá trị |
|----------|---------|
| Baud rate | 115 200 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| TX pin | P707 (PSEL = 0x05) |
| RX pin | P706 (PSEL = 0x05) |
| PCLKA | 100 MHz |
| SEMR | 0x40 (BGDM=1, ABCS=0) |
| BRR | 53 → `BRR = 100 000 000 / (16 × 115200) − 1 ≈ 53` |

---

## Dữ liệu đo được

Node đọc và truyền các thông số sau mỗi **3 giây**:

| Ký hiệu | Nguồn | Mô tả |
|---------|-------|-------|
| `T` | HS300x | Nhiệt độ (°C) |
| `H` | HS300x | Độ ẩm tương đối (%) |
| `IAQ` | ZMOD4410 | Chỉ số chất lượng không khí (1–5) |
| `TVOC` | ZMOD4410 | Tổng VOC (ppm) |
| `eCO2` | ZMOD4410 | CO₂ ước tính (ppm, 400–5000) |
| `Rel` | ZMOD4410 | Độ tin cậy IAQ (0–100%) |
| `EtOH` | ZMOD4410 | Nồng độ Ethanol (ppm) |

**Ví dụ output UART:**
```
T:35.22 C H:58.74% IAQ:1.00 TVOC:0.002 eCO2:400.0 Rel:94.82% EtOH:0.001 [Lv1-VeryGood 98.67%]
```

---

## Machine Learning – Decision Tree IAQ Classifier

### Mô tả mô hình

Mô hình là một **Decision Tree Classifier** được huấn luyện để phân loại chất lượng không khí thành **4 mức** theo chuẩn UBA (Umweltbundesamt – Cơ quan Môi trường Liên bang Đức).

| Class | Nhãn | IAQ Rating | TVOC | Ý nghĩa |
|-------|------|-----------|------|---------|
| 0 | `Lv1-VeryGood` | ≤ 1.99 | < 0.3 mg/m³ | Không khí sạch |
| 1 | `Lv2-Good` | 2.00 – 2.99 | 0.3 – 1.0 mg/m³ | Chất lượng tốt |
| 2 | `Lv3-Medium` | 3.00 – 3.99 | 1.0 – 3.0 mg/m³ | Đáng chú ý |
| 3 | `Lv4-Bad` | ≥ 4.00 | > 3.0 mg/m³ | Kém / Nguy hiểm |

### Input features

```c
model_input[0] = temp;                          // temp
model_input[1] = humi;                          // Humidity (%)
model_input[2] = iaq_2nd_gen_data.etoh;         // Ethanol (ppm)
model_input[3] = iaq_2nd_gen_data.tvoc;         // TVOC (ppm)
model_input[4] = iaq_2nd_gen_data.iaq;          // iaq score
```

### Cách inference chạy trên MCU

Toàn bộ mô hình được export thành hàm C thuần `score()` nhúng thẳng vào `hal_entry.c` — **không cần thư viện ML, không cần heap, không cần float printf**:

```c
double model_input[5];
double model_output[4];   // xác suất từng class

score(model_input, model_output);

// Lấy class có xác suất cao nhất (argmax)
int pred = 0;
for (int i = 1; i < 4; i++)
    if (model_output[i] > model_output[pred]) pred = i;
```

### Tài nguyên tiêu thụ

| Resource | Giá trị |
|----------|---------|
| Flash (model) | ~1 KB |
| RAM | `double[5]` input + `double[4]` output = 72 bytes stack |
| Thời gian inference | < 1 µs @ 200 MHz |
| Thư viện ngoài | Không (chỉ dùng `string.h`) |

---

## Cấu trúc thư mục

```
BTL/
├── src/
│   └── hal_entry.c        # Entry point: UART init, sensor read, ML inference
├── ra/
│   └── fsp/               # Renesas FSP drivers (I²C, GPIO, SCI)
├── ra_cfg/
│   └── fsp_cfg/           # FSP configuration headers
├── ra_gen/                # Auto-generated code (FSP)
├── configuration.xml      # FSP project configuration
└── README.md              # File này
```

---

## Quy trình build & flash

```bash
# 1. Mở project trong e2 studio
# 2. Mở configuration.xml → Generate Project Content (biểu tượng bánh răng)
# 3. Project → Build Project (Ctrl+B)
# 4. Run → Debug As → Renesas GDB Hardware Debugging
```

**Kiểm tra output:**
Mở Hercules SETUP Utility (hoặc bất kỳ Serial Monitor nào), chọn:
- Port: COMx
- Baud: 115200, 8N1, No handshake

---

## Lưu ý quan trọng

### Warm-up cảm biến ZMOD4410

| Giai đoạn | Thời gian | IAQ | Reliability |
|-----------|-----------|-----|-------------|
| Khởi động | 0 – 5 phút | = 1.00 | thấp |
| Warm-up | 5 – 60 phút | = 1.00 | tăng dần |
| Ổn định | > 60 phút | giá trị thực | ~100% |
| Tối ưu | 48 giờ liên tục | chính xác nhất | 100% |

> IAQ = 1.00 trong giai đoạn đầu là **bình thường**, không phải lỗi.

### Độ chính xác cảm biến (theo datasheet)

| Thông số | Độ chính xác |
|----------|-------------|
| TVOC | ±25% (không calibration thêm) |
| IAQ | ±10% |
| eCO2 | ±25% so với NDIR reference |

### Không dùng `printf float`

Dự án sử dụng hàm `ftos()` tự viết để tránh lỗi buffer overflow khi dùng `%f` trên embedded compiler (GCC ARM mặc định không hỗ trợ float printf):

```c
static void ftos(char *buf, float val) {
    // tách integer + decimal, dùng %ld thay %f
}
```

---

## Tác giả & môi trường phát triển

| Mục | Chi tiết |
|-----|----------|
| IDE | e2 studio 2024 |
| FSP | Renesas Flexible Software Package |
| Compiler | GCC ARM Embedded |
| MCU | Renesas RA6M5 |
| PCLKA | 100 MHz |
| Debug | Renesas E2 Lite / J-Link |
