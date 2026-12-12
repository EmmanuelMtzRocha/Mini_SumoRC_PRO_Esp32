# Documentación de codigo — Minisumo RC (Control PS5)

Este documento describe la estructura del ccodigo, requisitos de compilación, lógica de control diferencial y protocolos de seguridad del código `Mini_SumoRC_Pro_Esp32.ino`, diseñado específicamente para la PCB de minisumo RC basada en **ESP32 (38 pines)** y driver dual **TB6612FNG**.

---

## 1\. Requisitos de Software y Configuración del Entorno

Para compilar y cargar el firmware sin errores de memoria o compatibilidad de periféricos, configura **Arduino IDE** con los siguientes parámetros:

| Parámetro | Configuración Requerida | Justificación Técnica |
| :---- | :---- | :---- |
| **Placa (Board)** | `ESP32 Dev Module` | Compatible con el módulo ESP32-WROOM-32 de 38 pines. |
| **Core ESP32** | `Arduino-ESP32 v3.x` | Utiliza la API moderna `ledcAttach(pin, freq, res)` para control PWM. |
| **Librería Principal** | `esp-ps5` (`ps5Controller.h`) | Gestiona el enlace Bluetooth Classic y el almacenamiento de emparejamiento en NVS. |
| **Partition Scheme** | **`Huge APP (3MB No OTA/1MB SPIFFS)`** | **Obligatorio:** la pila Bluetooth del DualSense excede la partición estándar de 1.2 MB. |
| **Velocidad Monitor Serial** | `115200 baudios` | Para diagnóstico de estado de enlace Bluetooth durante pruebas |

---

## 2\. Asignación de Pines de Hardware (Pinout)

El mapeo de entradas y salidas coincide directamente con las pistas ruteadas en la PCB:

| Constante en Código | Pin Físico ESP32 | Señal en TB6612FNG | Dirección | Función |
| :---- | :---: | :---: | :---: | :---- |
| `PIN_PWMA` | **GPIO 18** | `PWMA` | Salida PWM | Regulación de velocidad del Motor A (Izquierdo). |
| `PIN_AIN1` | **GPIO 19** | `AIN1` | Salida Digital | Bit 1 de control de giro/freno Motor A. |
| `PIN_AIN2` | **GPIO 21** | `AIN2` | Salida Digital | Bit 2 de control de giro/freno Motor A. |
| `PIN_PWMB` | **GPIO 23** | `PWMB` | Salida PWM | Regulación de velocidad del Motor B (Derecho). |
| `PIN_BIN1` | **GPIO 22** | `BIN1` | Salida Digital | Bit 1 de control de giro/freno Motor B. |
| `PIN_BIN2` | **GPIO 17** | `BIN2` | Salida Digital | Bit 2 de control de giro/freno Motor B. |
| `PIN_STBY` | **GPIO 16** | `STBY` | Salida Digital | Habilitación general de etapas de potencia (con pull-down físico de `10 kΩ`). |
| `PIN_LED` | **GPIO 2** | *LED Integrado* | Salida Digital | Indicador visual de búsqueda (`250 ms` parpadeo) o enlace activo (fijo). |

---

## 3\. Arquitectura del codigo y Parámetros Configurables

### Constantes de Calibración&nbsp;

Al inicio del archivo se encuentran las constantes que permiten adaptar el comportamiento del robot sin modificar la lógica interna:

* **`PWM_FREQ` (`20000` Hz) y `PWM_RES` (`8` bits):** Genera una señal PWM de 20 kHz que elimina el zumbido audible en los motores y ofrece 256 niveles de velocidad (`0` a `255`).  
* **`POTENCIA_NORMAL` (`0.50f`) y `POTENCIA_TURBO` (`1.00f`):** Limita la entrega al 50 % en conducción normal para evitar pérdida de tracción (derrape) al girar, reservando el 100 % de corriente para empuje frontal.  
* **`INVERTIR_MOTOR_A` / `INVERTIR_MOTOR_B` (`bool`):** Banderas booleanas que invierten el signo de la velocidad por software en caso de que el cableado físico de algún motor haya quedado invertido.

### Descripción de Funciones Principales

1. **`controlarMotor(pinPwm, pinIn1, pinIn2, velocidad, invertir)`**

   * Aplica la inversión lógica si está habilitada y acota el valor al rango seguro `[-255, 255]`.  
   * **Avance (`velocidad > 0`):** Establece `IN1 = HIGH`, `IN2 = LOW` y escribe el ciclo de trabajo en el canal PWM.  
   * **Reversa (`velocidad < 0`):** Establece `IN1 = LOW`, `IN2 = HIGH` y escribe el valor absoluto en PWM.  
   * **Freno Activo (`velocidad == 0`):** Configura `IN1 = HIGH`, `IN2 = HIGH` (*Short-Brake* en el puente H del TB6612FNG), cortocircuitando las terminales del motor para ofrecer resistencia mecánica contra empujes externos.  
2. **`detenerTodo()`**

   * Desactiva inmediatamente el pin `STBY` (`LOW`), poniendo las salidas del driver en alta impedancia, y lleva ambos canales de motor a velocidad `0`.  
3. **Mezcla Diferencial Tipo Arcade (`loop()`)**

   * Convierte la lectura de los joysticks (`-128` a `127`) en comandos de tracción (`throttle`) y dirección (`steering`):&nbsp;  
   * Incluyen una zona muerta (`ps5.deadzone = 12.5`) para evitar movimientos involuntarios por desgaste mecánico de los potenciómetros del mando.

---

## 4\. Mapa de Controles (Mando DualSense PS5)

| Entrada en Mando PS5 | Variable en Librería | Acción en el Minisumo |
| :---- | :---: | :---- |
| **Stick Izquierdo (Eje Vertical)** | `-ps5.ly` | Aceleración hacia adelante (arriba) y reversa (abajo). |
| **Stick Derecho (Eje Horizontal)** | `ps5.rx` | Giro sobre su propio eje y control de curvas. |
| **Botón `R1` (Mantenido)** | `ps5.r1` | Activa el **Modo Turbo (100 % de potencia)** para embestidas. |
| **Botón `Cuadrado` (Mantenido)** | `ps5.square` | Activa el **Freno Electromagnético Total** en ambas ruedas. |
| **Botón `PS` \+ `Create`** | *Hardware DualSense* | Pone el control en modo descubrimiento Bluetooth (primer enlace). |

---

## 5\. Protocolos de Seguridad y arranque

### Mecanismo Failsafe Antidesconexión

En cada repetiición del ciclo principal (`loop()`), el microcontrolador evalúa `ps5.isConnected()`. Si el control se apaga, se queda sin batería o sale de rango en el dohyo:

1. Se ejecuta `detenerTodo()` en menos de un milisegundo, cortando la energía a los motores.  
2. El LED azul integrado (`GPIO 2`) comienza a parpadear cada `250 ms` indicando pérdida de enlace.

### Procedimiento de Primera Vinculación y Prueba en Banco

1. **Con el robot elevado (llantas sin tocar la superficie):** Energiza la PCB; el LED azul del ESP32 parpadeará rápidamente.  
2. **En el control de PS5 apagado:** Mantén presionados simultáneamente los botones **PS \+ Create** hasta que la barra luminosa parpadee en azul intermitente.  
3. **Confirmación de enlace:** Una vez emparejado, la luz del control quedará fija y el LED azul del ESP32 permanecerá encendido sin parpadear. *(Para futuros encendidos, basta con presionar únicamente el botón `PS`).*  
4. **Calibración de sentido de giro:** Empuja suavemente el stick izquierdo hacia adelante. Si alguna rueda gira en sentido contrario al frente del robot, cambia su bandera `INVERTIR_MOTOR_X` a `true` en el código y vuelve a cargar el programa.