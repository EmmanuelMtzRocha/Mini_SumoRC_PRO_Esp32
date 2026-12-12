# Documentación Técnica y Lista de Materiales (BOM)

## Controladora de Minisumo RC (ESP32 38 Pines \+ TB6612FNG \+ Mini560)

---

## 1\. Especificaciones Técnicas de la PCB

|  | Especificación | Notas del fabricante |
| :---- | :---- | :---- |
| **Proyecto** | Controladora Minisumo RC (Bluetooth PS3 / PS4/PS5) | Diseño generado mediante `EasyEda` |
| **Dimensiones de placa** | `95.0 mm × 68.0 mm` | Cumple con el límite reglamentario de `100 × 100 mm` |
| **Capas (Layers)** | 2 capas (`Top` y `Bottom`) | Estándar FR-4, espesor `1.6 mm`, cobre `1 oz` |
| **Hoyos para montaje** | Tornillería M3 | Ubicados en esquinas: `(±42.0 mm, ±29.0 mm)` |
| **Alimentación principal (`VBAT`)** | Batería LiPo 3S (`11.1 V` nominal / `12.6 V` máx.) | Entrada directa a `VM` del driver y `IN+` del Mini560 |
| **Regulación lógica** | `5.0 V` (Mini560) → `3.3 V` (regulador interno ESP32) | Filtrado con capacitor bulk de `470 µF` y cerámico `100 nF` |
| **Ancho de pistas (Potencia)** | `0.8 mm` (`VBAT`, `GND` potencia, `MA`, `MB`) | Soporte para corriente continua del TB6612FNG |
| **Ancho de pistas (Lógica)** | `0.6 mm` (`5 V`), `0.5 mm` (`3.3 V`), `0.35 mm` (señales) | Ruteo verificado con 0 errores&nbsp; |
| **Tecnología de montaje** | 100 % **Through-Hole (TH)** | Todos los componentes se sueldan por perforación |

---

## 2\. Lista de Materiales (BOM — Bill of Materials)

| Designador | Cantidad | Componente / Valor | Huella / Encapsulado (TH) | Especificación Eléctrica y Notas de Compra |
| :---- | :---: | :---- | :---- | :---- |
| **`ESP_IZQ`, `ESP_DER`** | 1 módulo. (2 tiras) | **ESP-32S (38 pines)** **de** **NODEMCU** \+ 2 tiras header hembra `1×19` | `DIP-38` (`2.54 mm` pitch, separación entre filas **`25.4 mm`**) | Verificar ancho físico antes de soldar; usar headers hembra para desmontar el ESP32 fácilmente. |
| **`TB_DER`, `TB_IZQ`** | 1 módulo. (2 tiras) | **Driver TB6612FNG** \+ 2 tiras header hembra `1×8` | `DIP-16` (`2.54 mm` pitch, separación entre filas **`17.78 mm`**) | Voltaje máx `13.5 V` operativo (`15 V` pico) corriente `1.2 A` continua (`3.2 A` pico) por canal. |
| **`MINI_IN/OUT`** | 1 módulo | **Regulador Step-Down Mini560 (5 V fijo)** \+ 4 pines macho |  | **Crítico:** debe ser la versión fija de **`5 V`** (no `3.3 V`, `9 V` ni `12 V`). |
| **`C_BULK`** | 1 | **Capacitor Electrolítico `470 µF`** | Axial TH | Mínimo **`25 V`** (nunca `16 V` o menos con LiPo 3S). **Componente polarizado.** |
| **`C_LOGIC`** | 1 | **Capacitor Cerámico `100 nF` (`104`)** | Lenteja TH&nbsp; | `50 V`, desacoplo de ruido en línea `3.3 V`. Sin polaridad. |
| **`R_STBY`** | 1 | **Resistencia `10 kΩ`** | Axial TH | `1/4 W`, tolerancia `5 %` o `1 %`. Pull-down en pin `STBY`. |
| **`J_BAT`** | 1 | **Header `1×2` pines** (o soldadura directa de cable) | `2.54 mm` pitch | Entrada batería LiPo (`Pin 1: +`, `Pin 2: -`). |
| **`J_MOTA`, `J_MOTB`** | 2 | **Headers `1×2` pines** | `2.54 mm` pitch | Salidas para Motor Izquierdo (`MA`) y Motor Derecho (`MB`). |

---

## 3\. Mapa de Conexiones y Pinout

### 3.1 Distribución de la energía

* **`J_BAT` (Pin 1\) → `VBAT` (`+`):** Alimenta en paralelo el polo positivo de **`C_BULK` (`+`)**, la entrada **`MINI_IN_P` (`IN+`)** del Mini560 y el pin **`VM`** del TB6612FNG (`TB_IZQ` pin 1).  
* **`J_BAT` (Pin 2\) → `GND` (`-`):** Tierra común conectada al polo negativo de **`C_BULK` (`-`)**, **`MINI_IN_N` (`IN-`)**, **`MINI_OUT_N` (`OUT-`)**, los pines `GND` del TB6612FNG y los pines `GND` del ESP32.  
* **`MINI_OUT_P` (`OUT+`) → `5V`:** Entrega `5.0 V` regulados al pin **`VIN / 5V`** del ESP32 (`ESP_IZQ` pin 19).  
* **`ESP_IZQ` (Pin 1\) → `3V3`:** Entrega `3.3 V` regulados al pin lógico **`VCC`** del TB6612FNG (`TB_IZQ` pin 2\) y al capacitor **`C_LOGIC`**.

### 3.2 Tabla de Señales (ESP32 ↔ TB6612FNG)

| Señal TB6612FNG | Pin en Módulo Driver | Pin Físico ESP32 (38 Pines) | GPIO en Código | Función |
| :---- | :---- | :---- | :---: | :---- |
| **`PWMA`** | `TB_DER` — Pin 1 | `ESP_DER` — Pin 9 | **`GPIO 18`** | Velocidad PWM Motor A (Izquierdo) |
| **`AIN2`** | `TB_DER` — Pin 2 | `ESP_DER` — Pin 6 | **`GPIO 21`** | Dirección 2 Motor A |
| **`AIN1`** | `TB_DER` — Pin 3 | `ESP_DER` — Pin 8 | **`GPIO 19`** | Dirección 1 Motor A |
| **`STBY`** | `TB_DER` — Pin 4 | `ESP_DER` — Pin 12 | **`GPIO 16`** | Habilitación driver (con pull-down `10 kΩ` a `GND`) |
| **`BIN1`** | `TB_DER` — Pin 5 | `ESP_DER` — Pin 3 | **`GPIO 22`** | Dirección 1 Motor B |
| **`BIN2`** | `TB_DER` — Pin 6 | `ESP_DER` — Pin 11 | **`GPIO 17`** | Dirección 2 Motor B |
| **`PWMB`** | `TB_DER` — Pin 7 | `ESP_DER` — Pin 2 | **`GPIO 23`** | Velocidad PWM Motor B (Derecho) |

### 3.3 Definición de Pines para Firmware (Arduino IDE / PlatformIO)

```c
// Definicion exacta de los pines para la PCB Minisumo RC ESP-32
#define PIN_PWMA 18
#define PIN_AIN1 19
#define PIN_AIN2 21

#define PIN_PWMB 23
#define PIN_BIN1 22
#define PIN_BIN2 17

#define PIN_STBY 16
```

---

## 4\. Protocolo de Ensamblaje y Verificación

> **Nota importante de corriente y cableado:** Los headers estándar de paso `2.54 mm` y las pistas de `0.8 mm` soportan la corriente nominal del TB6612FNG (`1.2 A`), pero si los motores entran en bloqueo (*stall*) prolongado durante un choque, los pines delgados pueden calentarse. Para mayor fiabilidad en combate, suelda los cables de la batería (calibre `18–20 AWG`) directamente en los orificios de `J_BAT` en lugar de usar cables Dupont finos.

### Paso 1: Orden de soldadura&nbsp;

1. Suelda la resistencia **`R_STBY` (`10 kΩ`)** y el capacitor cerámico **`C_LOGIC` (`100 nF`)**.  
2. Suelda las bases/headers hembra de **`ESP_IZQ`**, **`ESP_DER`**, **`TB_DER`** y **`TB_IZQ`** (usa los módulos sin energía como guía para alinearlos antes de soldar todos los pines).  
3. Suelda los conectores **`J_BAT`**, **`J_MOTA`** y **`J_MOTB`**.  
4. Suelda el capacitor electrolítico **`C_BULK` (`470 µF / 25 V`)** respetando la serigrafía: pata larga en **`+`** (izquierda) y pata corta / franja blanca en **`-`** (derecha).

### Paso 2: Calibración y prueba del Mini560 antes de soldarlo

1. **Sin soldar el Mini560 a la PCB**, conecta la batería LiPo (`12.4 V`) a `IN+` e `IN-`.  
2. Mide con multímetro entre `OUT+` y `OUT-` y confirma que entregue **`5.0 V ± 0.1 V`**.  
3. Desconecta la batería y suelda el Mini560 en las 4 esquinas superiores con los pines positivos (**`OUT+`** izquierda, **`IN+`** derecha) hacia el borde superior de la PCB y los negativos hacia abajo.

### Paso 3: Prueba de encendido en vacío (sin módulos insertados)

1. Con el **ESP32** y el **TB6612FNG desmontados** de sus bases, conecta la batería en `J_BAT`.  
2. Mide con multímetro en el zócalo del ESP32 entre **`VIN`** (`ESP_IZQ` pin 19\) y **`GND`** (`ESP_IZQ` pin 14): debe marcar **`5.0 V`**.  
3. Desconecta la batería, inserta el TB6612FNG y el ESP32 (con su puerto USB apuntando hacia abajo) y procede a cargar el código de control Bluetooth.