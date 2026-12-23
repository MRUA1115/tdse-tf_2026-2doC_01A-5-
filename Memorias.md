<img src="https://www.fi.uba.ar/images/logo-fiuba.png" alt="FIUBA" width="50%">

# **Sistema de Riego Inteligente**

## **Memoria técnica del Trabajo Final**

**Materia:** Taller de Sistemas Embebidos (TdSE)  
**Placa base:** STM32 NUCLEO-F103RB  
**Fecha:** 23/12/2026  
**Cuatrimestre:** 2do cuatrimestre 2026  

### Integrantes del Grupo
| Padrón | Apellidos, Nombres |
| :----- | :--------------------- |
| 112146 | Coluzzi, Santino Leonel |
| 109894 | Kogan, Tobías Daniel |
| 112119 | Rúa, Martino Manuel |

---

# Resumen

[Presentar brevemente el problema abordado, el objetivo del sistema, las principales funcionalidades implementadas, la arquitectura de hardware y firmware y los resultados obtenidos.]

El presente trabajo describe el diseño e implementación de un sistema embebido de riego inteligente, destinado a supervisar distintas variables ambientales y del suelo, y actuar sobre ellas mediante actuadores.

[Completar con las características definitivas del prototipo y los resultados de su verificación.]

# Registro de versiones

| Revisión | Cambios realizados | Fecha |
|:---:|:---|:---:|
| 0.1 | Esqueleto inicial | 23/12/2026 |


# Índice general

[Generar automáticamente a partir de los encabezados del documento.]

---

# Capítulo 1: Introducción general

## 1.1 Motivación y problemática

[Describir la necesidad de automatizar el cuidado de cultivos o plantas mediante la supervisión de variables ambientales y del suelo.]

[Explicar las limitaciones de los métodos tradicionales de riego y la conveniencia de incorporar mecanismos de medición, regulación y supervisión.]

## 1.2 Objetivos del trabajo

### 1.2.1 Objetivo general

Desarrollar un sistema embebido capaz de supervisar las condiciones ambientales y del suelo, controlar automáticamente distintos actuadores y notificar al usuario a través de una aplicación para teléfono celular compatible con *Bluetooth*.

### 1.2.2 Objetivos específicos

- Medir temperatura, humedad, pH e iluminación.
- Supervisar el nivel de dos tanques independientes.
- Automatizar el riego y la dosificación de una solución correctora de pH.
- Controlar la ventilación y la iluminación artificial.
- Incorporar modos de funcionamiento automático, manual, configuración, apagado y falla.
- Permitir la configuración y persistencia de parámetros.
- Implementar una interfaz local mediante LCD y pulsadores.
- Transmitir las mediciones y el estado del sistema mediante BLE.
- Cumplir las restricciones temporales de la arquitectura de ejecución.

## 1.3 Descripción general del sistema

[Presentar el funcionamiento general del sistema, identificando las entradas, el procesamiento y las salidas.]

Se recomienda incluir aquí un diagrama en bloques simplificado que permita comprender el funcionamiento global sin entrar todavía en detalles de implementación.

Elementos principales:

- Unidad de control NUCLEO-F103RB.
- Subsistema de sensores.
- Subsistema de actuadores.
- Interfaz de usuario.
- Almacenamiento no volátil.
- Comunicación inalámbrica HM-10.
- Sistema de alimentación.

## 1.4 Análisis de sistemas similares

[Reutilizar y adaptar el análisis de productos comerciales desarrollado en la Propuesta.md.]

Incluir:

- Descripción de las soluciones comerciales analizadas.
- Funcionalidades disponibles.
- Tecnologías de medición y actuación.
- Mecanismos de interacción y comunicación.
- Comparación de sus características con las necesidades del proyecto.

## 1.5 Alcance y limitaciones

[Definir qué funcionalidades quedaron incluidas en el prototipo y cuáles fueron excluidas o modificadas durante el desarrollo.]

Distinguir entre:

- Funcionalidades originalmente previstas.
- Funcionalidades efectivamente implementadas.
- Limitaciones técnicas o económicas.
- Posibles ampliaciones futuras.

---

# Capítulo 2: Introducción específica

## 2.1 Requisitos funcionales y no funcionales

[Reutilizar la tabla de requisitos de la Propuesta.md, actualizando su contenido según la implementación definitiva.]

### 2.1.1 Sensores y adquisición de datos

- Medición de temperatura y humedad mediante DHT22.
- Medición de pH mediante entrada analógica.
- Medición de iluminación mediante LDR.
- Medición de nivel de ambos tanques mediante sensores ultrasónicos.

### 2.1.2 Actuadores y control

- Válvula solenoide de riego.
- Válvula solenoide de solución correctora.
- Ventilador.
- Lámpara LED.

### 2.1.3 Modos de operación y seguridad

- APAGADO.
- SET_UP.
- FALLA.
- MANUAL.
- AUTOMÁTICO.

### 2.1.4 Interfaz y comunicación

- LCD 16x2 mediante I2C.
- Pulsadores y DIP switches.
- Buzzer.
- Comunicación BLE mediante HM-10.

### 2.1.5 Almacenamiento y restricciones temporales

- Persistencia de configuraciones en Flash.
- Verificación CRC.
- Ejecutor cíclico con período de tick de 1 ms.
- Restricción temporal de ejecución menor a 1 ms por vuelta, con la excepción documentada de escritura en Flash.

## 2.2 Evolución de los requisitos

[Documentar las diferencias entre la propuesta inicial y la solución finalmente implementada.]

Se recomienda utilizar una tabla:

| Requisito original | Modificación realizada | Justificación |
|:---|:---|:---|
| Sensor analógico de temperatura | DHT22 | [Completar] |
| Sensor analógico de nivel | Sensor ultrasónico | [Completar] |
| Sensor de pH comercial | Potenciómetro de simulación | Costo del sensor |
| [Otros cambios] | [Completar] | [Completar] |

## 2.3 Casos de uso y comportamiento esperado

### 2.3.1 Operación automática

[Describir la supervisión de variables y la activación automática de los actuadores.]

### 2.3.2 Operación manual

[Describir la navegación por los menús y el accionamiento manual de los actuadores.]

### 2.3.3 Configuración de parámetros (SET_UP)

[Describir la modificación, confirmación, validación y almacenamiento de parámetros.]

### 2.3.4 Gestión de fallas

[Describir la detección de niveles insuficientes, bloqueo de actuadores, señalización y recuperación.]

### 2.3.5 Monitoreo mediante aplicación móvil

[Describir la transmisión de información y el comportamiento del sistema cuando no existe conexión con el teléfono.]

## 2.4 Descripción de los componentes principales

### 2.4.1 Unidad de procesamiento

[STM32F103RBT6 y placa NUCLEO-F103RB. Características relevantes para el proyecto.]

### 2.4.2 Sensores

[Principio de funcionamiento de cada sensor, características y señales entregadas.]

### 2.4.3 Actuadores

[Características eléctricas y funcionales de válvulas, ventilador y lámpara.]

### 2.4.4 Interfaz y comunicación

[Características del LCD, PCF8574, pulsadores, buzzer y módulo HM-10.]

### 2.4.5 Alimentación

[Descripción de la fuente de 24 V y las tensiones de alimentación requeridas.]

---

# Capítulo 3: Diseño e implementación

## 3.1 Arquitectura general del sistema

### 3.1.1 Diagrama de arquitectura

[Presentar el diagrama detallado de interconexión entre sensores, microcontrolador, actuadores, interfaz, almacenamiento y comunicación.]

### 3.1.2 Organización modular

[Explicar la separación funcional del sistema en módulos independientes.]

Se propone distinguir los siguientes módulos:

- Adquisición de sensores.
- Gestión del sistema y modos de operación.
- Control de actuadores.
- Interfaz de usuario.
- Comunicación BLE.
- Almacenamiento de configuraciones.

### 3.1.3 Flujo de información entre módulos

[Explicar cómo se comparten las mediciones, parámetros, eventos y órdenes de actuación.]

## 3.2 Diseño e implementación del hardware

### 3.2.1 Unidad de control y asignación de periféricos

- Características del STM32F103RBT6.
- Configuración de reloj.
- Configuración de GPIO.
- Asignación de canales ADC.
- Configuración de temporizadores.
- Configuración de I2C y UART.

Incluir tabla de asignación de pines.

### 3.2.2 Subsistema de adquisición analógica

#### 3.2.2.1 Medición de pH

[Describir la entrada PA0, el ADC y el circuito de simulación mediante potenciómetro.]

#### 3.2.2.2 Medición de iluminación

[Describir el divisor resistivo con LDR y la entrada PA1.]

#### 3.2.2.3 Acondicionamiento y conversión de señales

[Explicar resolución del ADC, referencias, escalado y conversión a unidades físicas cuando corresponda.]

### 3.2.3 Subsistema de adquisición digital

#### 3.2.3.1 Sensor DHT22

[Describir el protocolo de comunicación, las señales de temperatura y humedad y la utilización de TIM3.]

#### 3.2.3.2 Sensores ultrasónicos

[Describir el principio de medición, señales TRIG y ECHO y utilización de TIM2.]

#### 3.2.3.3 Conversión de distancia a nivel y volumen

[Describir la geometría de los tanques, la conversión de distancia en altura y el cálculo del volumen disponible.]

### 3.2.4 Etapas de potencia y actuadores

#### 3.2.4.1 Válvula solenoide de riego

[Esquemático, componentes, alimentación y circuito de accionamiento.]

#### 3.2.4.2 Válvula solenoide de solución correctora

[Esquemático y circuito de accionamiento.]

#### 3.2.4.3 Ventilador

[Etapa de potencia y control.]

#### 3.2.4.4 Lámpara LED

[Etapa de potencia y control.]

### 3.2.5 Interfaz física

#### 3.2.5.1 LCD 16x2 y expansor PCF8574

[Conexión I2C y alimentación.]

#### 3.2.5.2 Pulsadores y DIP switches

[Conexiones, polarización y antirrebote.]

#### 3.2.5.3 Buzzer

[Etapa de accionamiento y señalización.]

### 3.2.6 Alimentación y distribución de tensiones

[Describir la fuente de 24 V, los reguladores de 12 V, 5 V y 3,3 V, y la distribución de potencia.]

### 3.2.7 Diseño de PCB y montaje

[Incluir esquemático completo, diseño de PCB, vistas de montaje, conectores y fotografías del prototipo.]

### 3.2.8 Tabla de conexiones y materiales

[Incluir pinout definitivo y lista de materiales (BOM), indicando referencias y características relevantes.]

## 3.3 Diseño e implementación del firmware

### 3.3.1 Arquitectura de ejecución

[Describir el modelo Bare Metal, Event-Triggered System y ejecutor cíclico.]

Incluir:

- Tick de 1 ms.
- SysTick y callback.
- Super-loop.
- Ejecución cooperativa de tareas.
- Restricciones de ejecución no bloqueante.

### 3.3.2 Organización del software y módulos

[Presentar la estructura de archivos y directorios del firmware.]

Describir la responsabilidad e interfaz de cada módulo:

- `task_sensor`: adquisición y actualización de mediciones.
- `task_system`: gestión de modos, decisiones y eventos.
- `task_actuator`: control de las salidas.
- `task_display`: actualización de la pantalla y navegación.
- `task_comm`: generación y transmisión de tramas BLE.

### 3.3.3 Gestión de sensores

[Describir la implementación de los drivers y el procesamiento de las mediciones.]

Separar por dispositivo:

- ADC y conversión de valores analógicos.
- DHT22 y captura de señales mediante temporizadores.
- Sensores ultrasónicos y medición de tiempos de vuelo.
- Simulación de sensores mediante potenciómetro.

### 3.3.4 Gestión de actuadores

[Describir las interfaces de control y la lógica de activación de cada actuador.]

#### 3.3.4.1 Control de riego

[Condiciones de activación, dosificación volumétrica y finalización.]

#### 3.3.4.2 Corrección de pH

[Umbral de activación, dosis, tiempo de mezcla y límite máximo de dosificación.]

#### 3.3.4.3 Control de temperatura

[Condiciones de activación y desactivación del ventilador.]

#### 3.3.4.4 Control de iluminación

[Condiciones de activación y desactivación de la lámpara.]

### 3.3.5 Máquina de estados y gestión de modos

[Presentar el diagrama de estados global.]

Describir individualmente:

- APAGADO.
- SET_UP.
- FALLA.
- MANUAL.
- AUTOMÁTICO.

Explicar la jerarquía de prioridades y las transiciones entre estados.

### 3.3.6 Gestión de seguridad y fallas

[Describir las condiciones de falla, las acciones de protección, la señalización y los mecanismos de recuperación.]

Incluir especialmente:

- Detección de tanque por debajo del nivel mínimo.
- Histéresis para recuperación.
- Finalización de una dosificación en curso.
- Bloqueo de actuadores.
- Alarmas locales y remotas.

### 3.3.7 Interfaz de usuario y navegación

[Presentar el árbol de menús y los diagramas de navegación.]

Describir los botones NEXT, OK y BACK, el antirrebote, las pantallas del LCD y las validaciones de parámetros.

### 3.3.8 Almacenamiento no volátil

[Describir la organización de los parámetros en Flash, la escritura, lectura y validación mediante CRC.]

Explicar por qué la escritura se realiza únicamente al salir de SET_UP cuando existen cambios confirmados.

### 3.3.9 Comunicación inalámbrica

[Describir la comunicación UART con el HM-10.]

Incluir:

- Configuración de USART1.
- Velocidad de transmisión.
- Formato de las tramas.
- Información transmitida.
- Visualización mediante aplicación móvil.
- Funcionamiento autónomo ante desconexión.

### 3.3.10 Fragmentos de código relevantes

[Incluir únicamente los fragmentos que ayuden a explicar decisiones de diseño, máquinas de estados, adquisición, control y ejecución.]

Cada fragmento deberá tener numeración de líneas y una explicación asociada.

---

# Capítulo 4: Ensayos y resultados

## 4.1 Metodología de verificación

[Explicar el procedimiento utilizado para verificar cada módulo y el sistema completo.]

Definir los instrumentos de medición, condiciones de ensayo, criterios de aceptación y resultados esperados.

## 4.2 Ensayos del subsistema de sensores

### 4.2.1 Medición analógica mediante ADC

[Ensayos con potenciómetro y LDR. Comparación entre valores de entrada y valores procesados.]

### 4.2.2 Sensor DHT22

[Ensayos de temperatura y humedad, precisión, estabilidad y tiempos de adquisición.]

### 4.2.3 Sensores ultrasónicos

[Ensayos de distancia y nivel de los dos tanques. Error de medición y repetibilidad.]

## 4.3 Ensayos de actuadores

### 4.3.1 Válvulas solenoides

[Verificación de apertura, cierre y dosificación por volumen.]

### 4.3.2 Ventilador y lámpara

[Verificación de las condiciones de activación y desactivación.]

## 4.4 Ensayos de modos de operación y seguridad

[Verificar los cinco modos, prioridades, transiciones, fallas y recuperación.]

## 4.5 Ensayos de interfaz y comunicación

[Verificar LCD, botones, antirrebote, menús, buzzer y transmisión BLE.]

## 4.6 Ensayos de integración

[Presentar ensayos del sistema completo, fotografías y resultados.]

**Video demostrativo:** [Incluir enlace al video del prototipo funcionando.]

## 4.7 Análisis temporal del firmware

### 4.7.1 Medición del WCET de cada tarea

[Presentar la metodología de medición y los resultados para `task_sensor`, `task_system`, `task_actuator`, `task_display` y `task_comm`.]

### 4.7.2 Tiempo de ejecución del ejecutor cíclico

[Analizar el tiempo total de cada vuelta y verificar el requisito de 1 ms.]

### 4.7.3 Factor de utilización de CPU

[Presentar el cálculo del factor de utilización y discutir el margen temporal disponible.]

### 4.7.4 Escritura en memoria Flash

[Medir y documentar el tiempo de escritura como excepción al presupuesto temporal.]

## 4.8 Análisis de utilización de memoria

### 4.8.1 Ocupación de memoria Flash

[Incluir salida de Console y Build Analyzer.]

### 4.8.2 Ocupación de memoria RAM

[Describir las secciones text, data, bss y demás regiones informadas por el compilador.]

### 4.8.3 Análisis de capacidad disponible

[Comparar la ocupación obtenida con la capacidad total de la memoria del microcontrolador.]

## 4.9 Consumo eléctrico

### 4.9.1 Consumo de la línea de 3,3 V

[Medición de tensión y corriente.]

### 4.9.2 Consumo de la línea de 5 V

[Medición de tensión y corriente.]

### 4.9.3 Comparación entre funcionamiento normal y bajo consumo

[Incluir tablas y gráficos comparativos, explicando el procedimiento de medición.]

## 4.10 Verificación de requisitos

[Presentar una matriz de cumplimiento que relacione cada requisito original con su implementación y evidencia de verificación.]

| ID | Requisito | Estado final | Evidencia |
|:---:|:---|:---:|:---|
| 1.1 | Sensores | [Estado] | [Ensayo] |
| 1.2 | Actuadores | [Estado] | [Ensayo] |
| 1.3 | Modos y seguridad | [Estado] | [Ensayo] |
| 1.4 | Interfaz | [Estado] | [Ensayo] |
| 1.5 | Almacenamiento | [Estado] | [Ensayo] |
| 1.6 | Comunicación BLE | [Estado] | [Ensayo] |
| 1.7 | Hardware y tiempo real | [Estado] | [Ensayo] |

## 4.11 Documentación del desarrollo

[Incluir enlaces al repositorio, código fuente, esquemáticos, PCB, documentación de componentes y demás recursos relevantes.]

---

# Capítulo 5: Conclusiones

## 5.1 Resultados obtenidos

[Resumir los objetivos alcanzados, funcionalidades implementadas y resultados de los ensayos.]

## 5.2 Dificultades y decisiones de diseño

[Discutir los principales inconvenientes técnicos, económicos y temporales encontrados durante el desarrollo y cómo fueron resueltos.]

## 5.3 Trabajo futuro

[Proponer ampliaciones posibles.]

Algunas líneas de trabajo:

- Incorporación de un sensor de pH comercial.
- Optimización de las mediciones de nivel y dosificación.
- Mejoras en la interfaz de usuario.
- Incorporación de nuevas funcionalidades de monitoreo.
- Optimización del consumo energético.
- Mejoras en la detección y diagnóstico de fallas.

---

# Capítulo 6: Uso de herramientas de inteligencia artificial

## 6.1 Herramientas utilizadas

[Identificar las herramientas de IA utilizadas durante el desarrollo.]

## 6.2 Aplicaciones durante el desarrollo

[Describir los usos concretos: asistencia en programación, depuración, documentación, análisis de circuitos, interpretación de resultados, etc.]

## 6.3 Validación de los resultados

[Explicar cómo se verificaron las respuestas y propuestas generadas por IA, mediante simulaciones, documentación técnica, ensayos y revisión del grupo.]

---

# Capítulo 7: Bibliografía y referencias

[Incluir las referencias bibliográficas siguiendo el formato IEEE.]

Se recomienda separar, si resulta conveniente:

- Hojas de datos de componentes.
- Manuales de referencia del STM32.
- Documentación de STM32CubeIDE y HAL.
- Documentación del protocolo BLE y módulo HM-10.
- Bibliografía de sistemas embebidos y tiempo real.
- Documentación de herramientas de desarrollo.

---

# Anexos

## Anexo A: Esquemático eléctrico completo

## Anexo B: Diseño de PCB y vistas de montaje

## Anexo C: Asignación completa de pines

## Anexo D: Diagramas de máquinas de estados

## Anexo E: Estructura del código fuente

## Anexo F: Resultados experimentales complementarios

## Anexo G: Salidas de compilación y Build Analyzer
