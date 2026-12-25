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

El presente trabajo describe el diseño e implementación de un sistema embebido de riego inteligente sobre una placa NUCLEO-F103RB montada en una PCB diseñada a medida. El sistema supervisa temperatura ambiente, humedad y pH del suelo, iluminación y el nivel de dos tanques (agua y solución correctora), controlando mediante etapas de salida la activación de dos válvulas solenoide, un ventilador y una lámpara. Para la validación en banco del prototipo, los actuadores y sensores analógicos fueron reemplazados por LEDs indicadores y potenciómetros de simulación, respectivamente. El usuario interactúa localmente mediante un LCD 16x2 (I2C), un buzzer, botones (NEXT, OK, BACK), DIP switches y un pulsador SET_UP, mientras que un módulo HM-10 (BLE) transmite por UART el estado y el registro de las mediciones a una aplicación móvil.

# Registro de versiones

| Revisión | Cambios realizados | Fecha |
|:---:|:---|:---:|
| 0.1 | Esqueleto inicial | 23/12/2026 |


# Índice general
- [**Resumen**](#resumen)
- [**Registro de versiones**](#registro-de-versiones)
- [**Capítulo 1: Introducción general**](#capítulo-1-introducción-general)
  - [1.1 Motivación y problemática](#11-motivación-y-problemática)
  - [1.2 Objetivos del trabajo](#12-objetivos-del-trabajo)
    - [1.2.1 Objetivo general](#121-objetivo-general)
    - [1.2.2 Objetivos específicos](#122-objetivos-específicos)
  - [1.3 Descripción general del sistema](#13-descripción-general-del-sistema)
  - [1.4 Análisis de sistemas similares](#14-análisis-de-sistemas-similares)
  - [1.5 Alcance y limitaciones](#15-alcance-y-limitaciones)
- [**Capítulo 2: Introducción específica**](#capítulo-2-introducción-específica)
  - [2.1 Requisitos funcionales y no funcionales](#21-requisitos-funcionales-y-no-funcionales)
    - [2.1.1 Sensores y adquisición de datos](#211-sensores-y-adquisición-de-datos)
    - [2.1.2 Actuadores y control](#212-actuadores-y-control)
    - [2.1.3 Modos de operación y seguridad](#213-modos-de-operación-y-seguridad)
    - [2.1.4 Interfaz y comunicación](#214-interfaz-y-comunicación)
    - [2.1.5 Almacenamiento y restricciones temporales](#215-almacenamiento-y-restricciones-temporales)
  - [2.2 Evolución de los requisitos](#22-evolución-de-los-requisitos)
  - [2.3 Casos de uso y comportamiento esperado](#23-casos-de-uso-y-comportamiento-esperado)
    - [2.3.1 Operación automática](#231-operación-automática)
    - [2.3.2 Operación manual](#232-operación-manual)
    - [2.3.3 Configuración de parámetros (SET_UP)](#233-configuración-de-parámetros-set_up)
    - [2.3.4 Gestión de fallas](#234-gestión-de-fallas)
    - [2.3.5 Monitoreo mediante aplicación móvil](#235-monitoreo-mediante-aplicación-móvil)
  - [2.4 Descripción de los componentes principales](#24-descripción-de-los-componentes-principales)
    - [2.4.1 Unidad de procesamiento](#241-unidad-de-procesamiento)
    - [2.4.2 Sensores](#242-sensores)
    - [2.4.3 Actuadores](#243-actuadores)
    - [2.4.4 Interfaz y comunicación](#244-interfaz-y-comunicación)
    - [2.4.5 Alimentación](#245-alimentación)
- [**Capítulo 3: Diseño e implementación**](#capítulo-3-diseño-e-implementación)
  - [3.1 Arquitectura general del sistema](#31-arquitectura-general-del-sistema)
    - [3.1.1 Diagrama de arquitectura](#311-diagrama-de-arquitectura)
    - [3.1.2 Organización modular](#312-organización-modular)
    - [3.1.3 Flujo de información entre módulos](#313-flujo-de-información-entre-módulos)
  - [3.2 Diseño e implementación del hardware](#32-diseño-e-implementación-del-hardware)
    - [3.2.1 Unidad de control y asignación de periféricos](#321-unidad-de-control-y-asignación-de-periféricos)
    - [3.2.2 Subsistema de adquisición analógica](#322-subsistema-de-adquisición-analógica)
      - [3.2.2.1 Medición de pH](#3221-medición-de-ph)
      - [3.2.2.2 Medición de iluminación](#3222-medición-de-iluminación)
      - [3.2.2.3 Acondicionamiento y conversión de señales](#3223-acondicionamiento-y-conversión-de-señales)
    - [3.2.3 Subsistema de adquisición digital](#323-subsistema-de-adquisición-digital)
      - [3.2.3.1 Sensor DHT22](#3231-sensor-dht22)
      - [3.2.3.2 Sensores ultrasónicos](#3232-sensores-ultrasónicos)
      - [3.2.3.3 Conversión de distancia a nivel y volumen](#3233-conversión-de-distancia-a-nivel-y-volumen)
    - [3.2.4 Etapas de potencia y actuadores](#324-etapas-de-potencia-y-actuadores)
      - [3.2.4.1 Válvula solenoide de riego](#3241-válvula-solenoide-de-riego)
      - [3.2.4.2 Válvula solenoide de solución correctora](#3242-válvula-solenoide-de-solución-correctora)
      - [3.2.4.3 Ventilador](#3243-ventilador)
      - [3.2.4.4 Lámpara LED](#3244-lámpara-led)
    - [3.2.5 Interfaz física](#325-interfaz-física)
      - [3.2.5.1 LCD 16x2 y expansor PCF8574](#3251-lcd-16x2-y-expansor-pcf8574)
      - [3.2.5.2 Pulsadores y DIP switches](#3252-pulsadores-y-dip-switches)
      - [3.2.5.3 Buzzer](#3253-buzzer)
    - [3.2.6 Alimentación y distribución de tensiones](#326-alimentación-y-distribución-de-tensiones)
    - [3.2.7 Diseño de PCB y montaje](#327-diseño-de-pcb-y-montaje)
    - [3.2.8 Tabla de conexiones y materiales](#328-tabla-de-conexiones-y-materiales)
  - [3.3 Diseño e implementación del firmware](#33-diseño-e-implementación-del-firmware)
    - [3.3.1 Arquitectura de ejecución](#331-arquitectura-de-ejecución)
    - [3.3.2 Organización del software y módulos](#332-organización-del-software-y-módulos)
    - [3.3.3 Gestión de sensores](#333-gestión-de-sensores)
    - [3.3.4 Gestión de actuadores](#334-gestión-de-actuadores)
      - [3.3.4.1 Control de riego](#3341-control-de-riego)
      - [3.3.4.2 Corrección de pH](#3342-corrección-de-ph)
      - [3.3.4.3 Control de temperatura](#3343-control-de-temperatura)
      - [3.3.4.4 Control de iluminación](#3344-control-de-iluminación)
    - [3.3.5 Máquina de estados y gestión de modos](#335-máquina-de-estados-y-gestión-de-modos)
    - [3.3.6 Gestión de seguridad y fallas](#336-gestión-de-seguridad-y-fallas)
    - [3.3.7 Interfaz de usuario y navegación](#337-interfaz-de-usuario-y-navegación)
    - [3.3.8 Almacenamiento no volátil](#338-almacenamiento-no-volátil)
    - [3.3.9 Comunicación inalámbrica](#339-comunicación-inalámbrica)
    - [3.3.10 Fragmentos de código relevantes](#3310-fragmentos-de-código-relevantes)
- [**Capítulo 4: Ensayos y resultados**](#capítulo-4-ensayos-y-resultados)
  - [4.1 Metodología de verificación](#41-metodología-de-verificación)
  - [4.2 Ensayos del subsistema de sensores](#42-ensayos-del-subsistema-de-sensores)
    - [4.2.1 Medición analógica mediante ADC](#421-medición-analógica-mediante-adc)
    - [4.2.2 Sensor DHT22](#422-sensor-dht22)
    - [4.2.3 Sensores ultrasónicos](#423-sensores-ultrasónicos)
  - [4.3 Ensayos de actuadores](#43-ensayos-de-actuadores)
    - [4.3.1 Válvulas solenoides](#431-válvulas-solenoides)
    - [4.3.2 Ventilador y lámpara](#432-ventilador-y-lámpara)
  - [4.4 Ensayos de modos de operación y seguridad](#44-ensayos-de-modos-de-operación-y-seguridad)
  - [4.5 Ensayos de interfaz y comunicación](#45-ensayos-de-interfaz-y-comunicación)
  - [4.6 Ensayos de integración](#46-ensayos-de-integración)
  - [4.7 Análisis temporal del firmware](#47-análisis-temporal-del-firmware)
    - [4.7.1 Medición del WCET de cada tarea](#471-medición-del-wcet-de-cada-tarea)
    - [4.7.2 Tiempo de ejecución del ejecutor cíclico](#472-tiempo-de-ejecución-del-ejecutor-cíclico)
    - [4.7.3 Factor de utilización de CPU](#473-factor-de-utilización-de-cpu)
    - [4.7.4 Escritura en memoria Flash](#474-escritura-en-memoria-flash)
  - [4.8 Análisis de utilización de memoria](#48-análisis-de-utilización-de-memoria)
    - [4.8.1 Ocupación de memoria Flash](#481-ocupación-de-memoria-flash)
    - [4.8.2 Ocupación de memoria RAM](#482-ocupación-de-memoria-ram)
    - [4.8.3 Análisis de capacidad disponible](#483-análisis-de-capacidad-disponible)
  - [4.9 Consumo eléctrico](#49-consumo-eléctrico)
    - [4.9.1 Consumo de la línea de 3,3 V](#491-consumo-de-la-línea-de-33-v)
    - [4.9.2 Consumo de la línea de 5 V](#492-consumo-de-la-línea-de-5-v)
    - [4.9.3 Comparación entre funcionamiento normal y bajo consumo](#493-comparación-entre-funcionamiento-normal-y-bajo-consumo)
  - [4.10 Verificación de requisitos](#410-verificación-de-requisitos)
  - [4.11 Documentación del desarrollo](#411-documentación-del-desarrollo)
- [**Capítulo 5: Conclusiones**](#capítulo-5-conclusiones)
  - [5.1 Resultados obtenidos](#51-resultados-obtenidos)
  - [5.2 Dificultades y decisiones de diseño](#52-dificultades-y-decisiones-de-diseño)
  - [5.3 Trabajo futuro](#53-trabajo-futuro)
- [**Capítulo 6: Uso de herramientas de inteligencia artificial**](#capítulo-6-uso-de-herramientas-de-inteligencia-artificial)
  - [6.1 Herramientas utilizadas](#61-herramientas-utilizadas)
  - [6.2 Aplicaciones durante el desarrollo](#62-aplicaciones-durante-el-desarrollo)
  - [6.3 Validación de los resultados](#63-validación-de-los-resultados)
- [**Capítulo 7: Bibliografía y referencias**](#capítulo-7-bibliografía-y-referencias)
- [**Anexos**](#anexos)
  - [Anexo A: Esquemático eléctrico completo](#anexo-a-esquemático-eléctrico-completo)
  - [Anexo B: Diseño de PCB y vistas de montaje](#anexo-b-diseño-de-pcb-y-vistas-de-montaje)
  - [Anexo C: Asignación completa de pines](#anexo-c-asignación-completa-de-pines)
  - [Anexo D: Diagramas de máquinas de estados](#anexo-d-diagramas-de-máquinas-de-estados)
  - [Anexo E: Estructura del código fuente](#anexo-e-estructura-del-código-fuente)
  - [Anexo F: Resultados experimentales complementarios](#anexo-f-resultados-experimentales-complementarios)
  - [Anexo G: Salidas de compilación y Build Analyzer](#anexo-g-salidas-de-compilación-y-build-analyzer)




---

# Capítulo 1: Introducción general

## 1.1 Motivación y problemática

En el cuidado de plantas, jardinería y cultivo, darle a las plantas las condiciones necesarias para optimizar su desarrollo es esencial. Para ello, se analizan se les da agua y fertilizante, luz y sombra de acuerdo a la especie. Sin embargo, esto supone un gran esfuerzo para el agricultor, o dueño de plantas.   
La mayoría de las soluciones comerciales existentes son productos cerrados que resuelven únicamente una parte del problema: el riego por horario, que en algunos casos puede ajustarse con un sensor de humedad de suelo. Ninguno integra en un mismo sistema la corrección de pH con una solución, el control de temperatura con ventilación, la iluminación artificial y el aviso por nivel bajo de tanque.




## 1.2 Objetivos del trabajo

### 1.2.1 Objetivo general

El proyecto es un sistema de riego inteligente. Mide la temperatura ambiente, la humedad y el pH del suelo y la iluminación, y con esas lecturas maneja dos válvulas solenoide, un ventilador y una lámpara. Todo el control corre en una placa NUCLEO-F103RB montada sobre una PCB diseñada a medida por el grupo.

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

**Resultados esperados:**

1. Un prototipo funcional sobre PCB, con una NUCLEO-F103RB, que opera en los modos AUTOMÁTICO, MANUAL y SET_UP.
2. Ensayos que verifiquen que cada vuelta del ejecutor cíclico dura menos de 1 mS.
3. Aviso al usuario, en la placa y en el teléfono, cuando un tanque queda por debajo del nivel mínimo.
4. Estado de funcionamiento y registro de los sensores visibles en el teléfono en tiempo real.

## 1.3 Descripción general del sistema

```mermaid
flowchart LR
  subgraph PCB["PCB diseñada a medida"]
    subgraph MCU["NUCLEO-F103RB"]
      CORE["Ejecutor cíclico 1 mS<br/>task_sensor, task_system,<br/>task_actuator, task_display, task_comm"]
      FLASH["Flash interna"]
    end
    subgraph UI["Interfaz de usuario"]
      LCD["LCD 16x2"]
      BUZ["Buzzer"]
      BTN["Botones<br/>NEXT / OK / BACK"]
      DIP["DIP switches: ON/OFF y MAN/AUTO"]
      SETUP["Boton pulsador SET_UP"]
    end
    subgraph SENS["Sensores"]
      STEMP["Temperatura"]
      SHUM["Humedad de suelo"]
      SPH["pH"]
      SLUZ["Luz"]
      SN1["Nivel tanque agua"]
      SN2["Nivel tanque solución"]
    end
    subgraph DRV["Etapas de potencia"]
      D1["Driver V1"]
      D2["Driver V2"]
      D3["Driver ventilador"]
      D4["Driver lámpara"]
    end
    BLE["HC-05 (BLE 2.0)"]
    PWR["Fuente 24 V<br/>+ reguladores 12 V / 5 V / 3,3 V"]
  end

  APP["Teléfono: aplicación"]

  subgraph ACT["Actuadores"]
    V1["Válvula de riego"]
    V2["Válvula de solución"]
    FAN["Ventilador"]
    LAMP["Lámpara blanca"]
  end

  subgraph HID["Circuito hidráulico"]
    T1["Tanque de agua"]
    T2["Tanque de solución"]
    SUELO["Suelo / planta"]
  end

  CORE <--> FLASH
  CORE -- "I2C" --> LCD
  CORE -- "GPIO" --> BUZ
  BTN -- "GPIO" --> CORE
  DIP -- "GPIO" --> CORE
  SETUP -- "GPIO" --> CORE
  STEMP -- "ADC" --> CORE
  SHUM -- "ADC" --> CORE
  SPH -- "ADC" --> CORE
  SLUZ -- "ADC" --> CORE
  SN1 -- "ADC" --> CORE
  SN2 -- "ADC" --> CORE
  CORE -- "GPIO" --> D1
  CORE -- "GPIO" --> D2
  CORE -- "GPIO" --> D3
  CORE -- "GPIO" --> D4
  D1 --> V1
  D2 --> V2
  D3 --> FAN
  D4 --> LAMP
  T1 -.-> V1 -.-> SUELO
  T2 -.-> V2 -.-> SUELO
  SN1 -.- T1
  SN2 -.- T2
  CORE -- "UART" --> BLE
  BLE -- "BLE" --> APP
  PWR --> MCU
  PWR --> DRV
```

*Figura 1: Diagrama en bloques del sistema. Las líneas continuas son señales eléctricas y las punteadas el circuito hidráulico.*

Elementos principales:

- Unidad de control NUCLEO-F103RB.
- Subsistema de sensores.
- Subsistema de actuadores.
- Interfaz de usuario.
- Almacenamiento no volátil.
- Comunicación inalámbrica HC-05.
- Sistema de alimentación.

## 1.4 Análisis de sistemas similares

Para ubicar el proyecto frente a lo que ya existe, revisamos tres soluciones comerciales de riego con control inalámbrico. En la Tabla 5 se resume qué hace cada una, cómo se conecta y en qué se diferencia de nuestro sistema. No incluimos precios porque cambian seguido y varían según el país.

| Producto | Qué hace | Conexión | Diferencia con nuestro proyecto |
| :-- | :-- | :-- | :-- |
| **GARDENA Water Control Bluetooth** | Se conecta a canillas con rosca de 26,5 mm (G 3/4) o 33,3 mm (G 1) y se configura desde la app GARDENA Bluetooth, dentro de un radio de unos 10 m. Permite programar hasta 3 riegos automáticos con distintos horarios, duraciones y repeticiones, y se puede configurar una pausa por lluvia. Admite el sensor de humedad de suelo de GARDENA. Funciona con una pila alcalina de 9 V que no se incluye. | Bluetooth; el teléfono debe soportar Bluetooth Low Energy 4.0. | Riega por programa horario y, con el sensor opcional, puede tener en cuenta la humedad del suelo. |
| **Eve Aqua** | Controlador que se conecta a una canilla exterior y riega según los horarios que se cargan en la app Eve, con hasta 7 períodos de riego por día. Tiene un botón para abrir o cerrar el agua sin la app y, al terminar cada riego, muestra cuánta agua se usó, calculada con un caudal que el usuario puede ajustar. No depende de la nube ni de un puente para regar. Funciona con 2 pilas AA. | Bluetooth y Thread. Funciona solo con dispositivos Apple, y para controlarlo fuera de casa hace falta un HomePod, un HomePod mini o un Apple TV. | Riega por horario, puede frenar el riego en días de lluvia y reporta el consumo. |
| **RainPoint, temporizador Bluetooth para manguera** | Se conecta a la canilla y se programa desde la app RainPoint, con dos tipos de programa (riego a una hora fija o riego repetido en ciclos con pausas para que el suelo absorba), riego manual temporal sin cambiar el programa y un retraso por lluvia de 24, 48 o 72 horas. Una vez cargado el programa, riega aunque el teléfono se desconecte. | Bluetooth, con un alcance publicado de 60 m. | Riega por programa horario o en ciclos, con retraso por lluvia que el usuario elige. |

*Tabla 5: Soluciones existentes relevadas.*

Los tres son productos cerrados que resuelven una parte del problema: riego por horario, que en algunos casos se puede ajustar con un sensor de humedad de suelo. Ninguno integra el control de temperatura con ventilación, la iluminación con lámpara ni el aviso por nivel de tanque. Esa diferencia es lo que buscamos cubrir al juntar todas esas funciones en un solo sistema con un firmware diseñado para esto.


Incluir:

- Descripción de las soluciones comerciales analizadas.
- Funcionalidades disponibles.
- Tecnologías de medición y actuación.
- Mecanismos de interacción y comunicación.
- Comparación de sus características con las necesidades del proyecto.

## 1.5 Alcance y limitaciones


- **Exactitud de la dosis:** el volumen entregado se calcula con la variación de altura del tanque, así que la exactitud depende de la resolución del sensor de nivel. Con dosis chicas la variación de altura es chica y el error relativo aumenta.
- **Corte de alimentación en SET_UP:** los valores confirmados en una sesión se escriben en el Flash al salir de SET_UP. Si se corta la alimentación antes, se pierden y el sistema arranca con los valores guardados anteriormente.
- **APAGADO:** deja los actuadores en estado seguro pero no corta la alimentación. Para cortarla hay que desconectar la fuente.
- **Aplicación del teléfono:** solo recibe y muestra texto. No se puede controlar el sistema desde ella, y el aviso por buzzer suena únicamente en la placa.
- **Supuesto:** el formato de las líneas de texto que se envían al HM-10 lo define el grupo, y la aplicación las muestra tal como llegan.
- **Supuesto:** los modelos de sensores, las constantes de calibración de los tanques (sección y altura) y los valores por defecto de los umbrales se definen en la etapa de diseño. 
- **Simulación de sensores y actuadores**: Por razones de costo y portabilidad del prototipo en laboratorio, los sensores analógicos fueron reemplazados por potenciómetros y los actuadores (válvulas solenoide, ventilador y lámpara) por LEDs.
- **Exactitud de la dosis**: El volumen entregado se calcula con la variación de altura del tanque; la exactitud depende de la resolución de medición de nivel.
- **Corte de alimentación en SET_UP**: Los valores confirmados se escriben en la Flash recién al salir de SET_UP. Si se corta la energía antes, se pierden y el sistema arranca con los valores previos.
- **Modo APAGADO**: Deja los actuadores en estado seguro, pero no corta la alimentación (para eso hay que desconectar la fuente).
- **Aplicación móvil**: Solo recibe y muestra texto; no permite controlar el sistema remotamente, y el aviso por buzzer es exclusivamente local.
---

# Capítulo 2: Introducción específica

## 2.1 Requisitos funcionales y no funcionales

La Tabla 6 reúne los requisitos del sistema, agrupados por tema y con un identificador para poder referirnos a cada uno a lo largo del desarrollo del prototipo.

| Grupo | ID | Requisito |
| :-- | :-: | :-- |
| Sensores | 1.1 | El sistema medirá la temperatura ambiente. |
| | 1.2 | El sistema medirá la humedad del suelo con un sensor analógico. |
| | 1.3 | El sistema medirá el pH del suelo con un sensor analógico. |
| | 1.4 | El sistema medirá la iluminación ambiente. |
| | 1.5 | El sistema medirá de forma continua el nivel de cada tanque (agua y solución correctora) con un sensor analógico por tanque. |
| Actuadores | 2.1 | Una válvula solenoide regará cuando la humedad esté por debajo del mínimo configurado. |
| | 2.2 | Una segunda válvula solenoide entregará solución correctora cuando el pH supere el umbral configurado. |
| | 2.3 | Cada válvula entregará el volumen pedido, calculado como la sección del tanque por la diferencia de altura medida, y se cerrará al alcanzarlo. |
| | 2.4 | Un ventilador se activará cuando la temperatura supere el umbral configurado. |
| | 2.5 | Una lámpara blanca se activará cuando la luz esté por debajo del umbral configurado. |
| Modos y seguridad | 3.1 | El DIP switch de encendido en OFF llevará el sistema a APAGADO. |
| | 3.2 | Un segundo DIP switch elegirá el modo: nivel alto para AUTOMÁTICO y nivel bajo para MANUAL. |
| | 3.3 | Un boton pulsador llevará el sistema a SET_UP y lo mantendrá ahí hasta que se lo vuelva a presionar. En SET_UP los actuadores quedarán apagados. |
| | 3.4 | El modo de funcionamiento se determinará siguiendo el orden de prioridad establecido en la Tabla 2. |
| | 3.5 | Si un tanque queda por debajo del nivel mínimo, el sistema terminará la entrega en curso, pasará a FALLA, bloqueará los actuadores y solo saldrá de este modo, al rellenarse por encima del nivel mínimo establecido. |
| Interfaz en la placa | 4.1 | Un LCD 16x2 con PCF8574 por I2C mostrará el modo, las lecturas y los avisos. |
| | 4.2 | Los botones NEXT, OK y BACK actuarán solo en MANUAL y SET_UP. |
| | 4.3 | En MANUAL se recorrerán válvula de agua, válvula de solución, ventilador y lámpara. El ventilador y la lámpara tendrán submenú ON/OFF y las válvulas, submenú de volumen. |
| | 4.4 | En MANUAL no se podrá pedir un volumen mayor al que hay en el tanque. |
| | 4.5 | En SET_UP se editarán humedad mínima, temperatura máxima, luz mínima, pH máximo, nivel mínimo de cada tanque y volumen de dosis de cada válvula. OK confirmará cada valor y BACK lo descartará. |
| | 4.6 | En SET_UP el volumen de dosis de cada válvula no podrá superar el volumen correspondiente al nivel mínimo de su tanque. Si se intenta, el LCD lo rechazará. |
| | 4.7 | El buzzer avisará cuando un tanque quede por debajo del nivel mínimo. |
| Almacenamiento | 5.1 | Los umbrales, los niveles mínimos y los volúmenes de dosis confirmados se guardarán en la Flash interna con CRC. |
| | 5.2 | Se escribirá en Flash solo al salir de SET_UP y únicamente si el usuario confirmó algún valor. |
| Monitoreo | 6.1 | El firmware enviará por UART al HM-10, en forma periódica, líneas de texto con el modo, las lecturas de los sensores y los avisos. |
| | 6.2 | La aplicación del teléfono recibirá y mostrará ese texto. El sistema debe funcionar igual con el teléfono desconectado. |
| Tiempo real | 7.1 | Cada vuelta del ejecutor cíclico durará menos de 1 mS, salvo cuando se realiza la escritura de Flash, cuyo tiempo se medirá y documentará como excepción. |

*Tabla 6: Requisitos del proyecto.*

### 2.1.1 Sensores y adquisición de datos

- Medición de temperatura y humedad mediante DHT22.
- Medición de pH mediante entrada analógica.
- Medición de iluminación mediante LDR.
- Medición de nivel de ambos tanques mediante sensores ultrasónicos.

### 2.1.2 Actuadores y control

- Válvula solenoide de riego.
- Válvula solenoide de solución correctora.
- LED simulando el funcionamiento del ventilador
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
- Comunicación BLE mediante HC-05

### 2.1.5 Almacenamiento y restricciones temporales

- Persistencia de configuraciones en Flash.
- Verificación CRC.
- Ejecutor cíclico con período de tick de 1 ms.
- Restricción temporal de ejecución menor a 1 ms por vuelta, con la excepción documentada de escritura en Flash.

## 2.2 Evolución de los requisitos

| Requisito original | Modificación realizada | Justificación |
|:---|:---|:---|
| Sensor analógico de temperatura | DHT22 | Se optó por un sensor digital que permite obtener mediciones de temperatura y humedad relativa mediante un único dispositivo, simplificando el acondicionamiento de señales y la adquisición de datos. |
| Sensor analógico de nivel | Sensor ultrasónico | 	Se eligió un método de medición sin contacto con el líquido, evitando la necesidad de instalar sensores dentro de los tanques y facilitando la medición continua del nivel. |
| Sensor de pH comercial | Potenciómetro de simulación | Debido al elevado costo del sensor comercial, se optó por simular su señal de salida mediante un potenciómetro, permitiendo desarrollar y verificar la lógica de adquisición y control sin depender del sensor definitivo. |
| Módulo HM-10 | Módulo HC-05 | Debido a la falta de disponibilidad del HM-10, se reemplazó por un HC-05. Ambos permiten establecer una comunicación Bluetooth mediante UART, por lo que el cambio no modifica la arquitectura del firmware ni el mecanismo de transmisión de datos previsto. |

## 2.3 Casos de uso y comportamiento esperado

### 2.3.1 Operación automática

En el modo AUTOMÁTICO, el sistema supervisa periódicamente las variables ambientales y del suelo a partir de las mediciones de los sensores. En función de estas lecturas y de los umbrales previamente configurados, determina cuándo es necesario accionar cada uno de los actuadores.

Cuando la humedad del suelo desciende por debajo del valor mínimo establecido, se activa la válvula solenoide de riego. La cantidad de agua suministrada se determina a partir de la variación del nivel del tanque, considerando su sección transversal y el volumen de dosis configurado. Una vez alcanzado el volumen solicitado, la válvula se cierra y el sistema vuelve a evaluar la humedad del suelo. Si esta continúa por debajo del umbral, se inicia un nuevo ciclo de riego.

De manera análoga, cuando el pH medido supera el límite máximo configurado, se activa la válvula encargada de suministrar la solución correctora. Una vez entregada la dosis establecida, la válvula se cierra y se espera un intervalo de tiempo para permitir la mezcla de la solución con el suelo. Finalizado ese período, se realiza una nueva medición y, si el pH continúa fuera del rango esperado, se puede repetir el procedimiento hasta alcanzar el valor deseado o el límite máximo de dosificación establecido.

Por otra parte, el ventilador se activa cuando la temperatura ambiente supera el umbral máximo configurado, mientras que la lámpara LED blanca se enciende cuando la iluminación desciende por debajo del mínimo establecido. Ambos actuadores permanecen activos mientras las respectivas variables se encuentren fuera de los rangos definidos y se desactivan cuando las mediciones vuelven a condiciones aceptables.

Durante este modo, el usuario no interviene directamente sobre el accionamiento de los actuadores. Las decisiones de control son tomadas por el firmware a partir de las mediciones y los parámetros almacenados.

### 2.3.2 Operación manual

El modo MANUAL permite al usuario accionar individualmente los actuadores desde la interfaz local del sistema, independientemente de las decisiones que tomaría el control automático. La selección de este modo se realiza mediante el DIP switch correspondiente.

La interacción se lleva a cabo mediante los botones NEXT, OK y BACK, y las opciones disponibles se presentan en el LCD. Mediante NEXT se recorre la lista de actuadores, compuesta por la válvula de riego, la válvula de solución correctora, el ventilador y la lámpara. Al presionar OK sobre uno de ellos, se accede al submenú correspondiente.

Para el ventilador y la lámpara se dispone de una opción de encendido y apagado. En el caso de las válvulas solenoides, el usuario puede solicitar la entrega de un volumen determinado. El sistema controla la apertura de cada válvula hasta alcanzar el volumen solicitado, calculado a partir de la variación del nivel del tanque correspondiente.

Como medida de protección, no se permite solicitar un volumen superior al disponible en el tanque. Si el usuario introduce un valor que excede este límite, la solicitud es rechazada y se informa la situación mediante el LCD y la aplicación vinculada al módulo *Bluetooth*. El botón BACK permite regresar al menú anterior, mientras que OK confirma la acción seleccionada.

En este modo se suspenden las decisiones automáticas de control, aunque se mantienen las condiciones de seguridad del sistema. En particular, si alguno de los tanques desciende por debajo de su nivel mínimo, se activa el modo FALLA. Asimismo, al cambiar el DIP switch a la posición AUTOMÁTICO, el sistema retoma el control automático de los actuadores.

### 2.3.3 Configuración de parámetros (SET_UP)

El modo SET_UP permite modificar los parámetros que determinan el comportamiento del sistema. Se accede mediante un pulsador dedicado, que permanece enclavado durante toda la configuración. Mientras este modo se encuentra activo, los actuadores permanecen apagados y no se ejecutan las acciones de control automático ni manual.

La navegación por las opciones se realiza mediante los botones NEXT, OK y BACK. El usuario puede seleccionar y modificar los siguientes parámetros:
- Humedad mínima del suelo.
- Temperatura máxima permitida.
- Iluminación mínima.
- Umbral de pH.
- Nivel mínimo de cada tanque.
- Volumen de dosis de la válvula de riego.
- Volumen de dosis de la válvula de solución correctora.
Una vez seleccionado un parámetro, el usuario puede modificar su valor y confirmarlo mediante OK. Si desea descartar la modificación, puede utilizar BACK. De esta manera, únicamente los valores confirmados se consideran cambios válidos dentro de la sesión de configuración.

Además, se establecen restricciones para evitar configuraciones incompatibles con las condiciones de funcionamiento del sistema. En particular, el volumen de dosis de cada válvula no puede superar el volumen disponible correspondiente al nivel mínimo establecido para su tanque. Si se intenta ingresar un valor que incumple esta condición, el sistema rechaza la modificación y lo informa mediante el LCD.

Para finalizar la configuración, el usuario vuelve a presionar el pulsador SET_UP, que deja de estar enclavado. En ese momento, si se confirmó al menos una modificación, los nuevos parámetros se almacenan en la memoria Flash interna del microcontrolador, incorporando un mecanismo de verificación mediante CRC. Si no se confirmó ningún cambio, no se realiza ninguna escritura. De esta manera, se evita efectuar escrituras innecesarias en la memoria no volátil.

### 2.3.4 Gestión de fallas

El sistema cuenta con un mecanismo de detección y gestión de fallas destinado a prevenir el funcionamiento de los actuadores cuando las condiciones de operación no son adecuadas. En particular, se contempla la detección de niveles insuficientes de agua o solución en cualquiera de los tanques supervisados.

**Detección de fallas**

La condición de falla se activa cuando el nivel medido de alguno de los tanques desciende por debajo del nivel mínimo configurado. Las mediciones de nivel se supervisan periódicamente y, durante las operaciones de dosificación, se habilita un monitoreo para detectar una posible condición de nivel insuficiente.

**Respuesta del sistema**

Ante la detección de esta condición, el sistema ingresa en el estado `FALLA`, que tiene prioridad sobre los modos de operación manual y automático.

Si la condición se detecta mientras se está ejecutando una operación de dosificación, se permite completar el volumen solicitado. Una vez finalizada dicha operación, el sistema procede a cerrar las válvulas y desactivar los demás actuadores, como el ventilador y la lámpara.

Mientras permanezca activa la condición de falla, se desactivan los nuevos accionamientos de los actuadores, tanto desde la lógica automática como desde las órdenes manuales del usuario. De esta manera, se evita iniciar nuevas operaciones que puedan comprometer el funcionamiento del sistema.

**Señalización de fallas**

La condición de falla se comunica al usuario mediante distintos mecanismos de señalización:

- **Pantalla LCD:** presenta un mensaje que informa la existencia de una condición de falla.
- **Alarma sonora:** se activa el buzzer para advertir al usuario.
- **Aplicación móvil:** se envía una notificación de falla cuando existe una conexión BLE disponible.

Estas señales permiten identificar que el sistema se encuentra en el estado `FALLA` y requiere la intervención del usuario.

**Recuperación del sistema**

La recuperación se produce cuando el usuario repone el contenido del tanque que originó la falla y el sistema detecta que su nivel vuelve a superar el mínimo configurado.

Una vez verificada esta condición, el sistema abandona automáticamente el estado `FALLA` y restablece el modo de funcionamiento correspondiente, de acuerdo con la configuración establecida mediante los selectores DIP y los parámetros almacenados durante el proceso `SET_UP`.

De esta manera, se garantiza que los actuadores permanezcan desactivados mientras perdure una condición de nivel insuficiente y que la operación normal únicamente se reanude cuando se hayan restablecido las condiciones necesarias.

### 2.3.5 Monitoreo mediante aplicación móvil

El sistema incorpora un mecanismo de monitoreo inalámbrico que permite al usuario consultar el estado de funcionamiento y las variables medidas mediante una aplicación móvil. La comunicación se establece a través de un módulo Bluetooth conectado al microcontrolador mediante una interfaz UART.

**Transmisión de información**

El microcontrolador transmite periódicamente información hacia el módulo Bluetooth, que se encarga de reenviarla al dispositivo móvil conectado. Los datos se transmiten mediante mensajes de texto que contienen información relevante sobre el funcionamiento del sistema.

Entre los datos enviados se incluyen:

- **Modo de funcionamiento:** indica si el sistema se encuentra operando en modo automático o manual.
- **Variables medidas:** incluye las lecturas de los sensores de humedad, temperatura, pH e iluminación.
- **Niveles de los tanques:** informa las mediciones correspondientes a los depósitos de agua y solución correctora.
- **Avisos y condiciones de falla:** comunica situaciones relevantes detectadas durante la supervisión del sistema, como la presencia de niveles insuficientes.

La aplicación móvil recibe estos mensajes y presenta la información al usuario, permitiéndole consultar el estado general del sistema sin necesidad de encontrarse junto al dispositivo.

**Limitaciones de comunicación**

La comunicación inalámbrica tiene carácter exclusivamente unidireccional: el microcontrolador transmite información hacia la aplicación, pero no recibe instrucciones provenientes del teléfono. Por lo tanto, la aplicación no permite modificar parámetros de configuración, cambiar el modo de funcionamiento ni accionar los actuadores. Estas operaciones deben realizarse directamente mediante los controles físicos del dispositivo.

**Funcionamiento sin conexión**

La disponibilidad de la conexión Bluetooth no constituye una condición necesaria para el funcionamiento del sistema. En caso de que el teléfono no se encuentre conectado, se interrumpirá únicamente la transmisión de información hacia la aplicación móvil.

El microcontrolador continuará ejecutando normalmente las tareas de adquisición de datos, supervisión de variables y control de actuadores, sin alterar la lógica de funcionamiento automático ni manual. Asimismo, los mecanismos locales de señalización y notificación, como la pantalla LCD y el buzzer, permanecerán funcionando.

Cuando se restablezca la conexión inalámbrica, podrá reanudarse la transmisión de información hacia la aplicación, sin que sea necesario reiniciar el sistema.

## 2.4 Descripción de los componentes principales

En esta sección se describen los principales componentes electrónicos y electromecánicos que conforman el sistema, detallando sus características, funciones y participación dentro de la arquitectura general. Se incluyen los elementos de procesamiento, adquisición de datos, accionamiento, alimentación y comunicación, así como los dispositivos de interacción con el usuario.

El objetivo es presentar los criterios de elección y la función de cada componente, proporcionando una visión general de la implementación del sistema y de la integración entre sus distintas partes asociadas.

### 2.4.1 Unidad de procesamiento

La unidad de procesamiento está constituida por el microcontrolador **STM32F103RBT6**, integrado en la placa de desarrollo **NUCLEO-F103RB**, ambas pertenecientes a STMicroelectronics. Este dispositivo se encarga de ejecutar la lógica de control, adquirir las señales provenientes de los sensores, procesar las mediciones y gestionar el accionamiento de los distintos actuadores y los mecanismos de comunicación del sistema.

El STM32F103RBT6 está basado en una arquitectura ARM Cortex-M3 de 32 bits, con una frecuencia máxima de funcionamiento de 72 MHz. Dispone de 128 KB de memoria Flash para el almacenamiento del programa y 20 KB de memoria SRAM para las variables y estructuras de datos utilizadas durante su ejecución.

Entre sus principales características, relevantes para la implementación del proyecto, se destacan:

- **Conversión analógico-digital (ADC):** dispone de dos convertidores ADC de 12 bits, con hasta 16 canales de entrada cada uno. Esta característica permite adquirir las señales analógicas provenientes de los sensores de pH e iluminación, así como las correspondientes a los sensores de nivel de los tanques.
- **Entradas y salidas digitales (GPIO):** cuenta con una amplia disponibilidad de terminales configurables como entradas o salidas digitales. Se utilizan para la lectura de pulsadores, switches y otras señales de estado, así como para el control de los circuitos de accionamiento de los actuadores.
- **Interfaces de comunicación:** incorpora hasta tres interfaces USART, dos interfaces I²C y dos interfaces SPI. En particular, las interfaces USART permiten establecer la comunicación con el módulo Bluetooth y disponer de un canal serie para depuración, mientras que I²C facilita la conexión con periféricos como la pantalla LCD mediante su adaptador.
- **Temporizadores:** dispone de tres temporizadores de propósito general de 16 bits y un temporizador avanzado, que permiten implementar bases de tiempo, generar señales PWM y gestionar tareas periódicas del sistema.
- **Interrupciones y DMA:** cuenta con mecanismos de interrupción y acceso directo a memoria (DMA), que permiten gestionar eventos de periféricos y transferencias de datos reduciendo la intervención directa del procesador.

Por su parte, la placa NUCLEO-F103RB proporciona los elementos necesarios para facilitar el desarrollo y la implementación del sistema. Incorpora un programador y depurador ST-LINK/V2-1, que permite cargar el firmware y realizar tareas de depuración mediante una conexión USB, sin requerir hardware adicional. Además, dispone de conectores de expansión compatibles con Arduino Uno R3 y conectores ST Morpho, que permiten acceder a las terminales del microcontrolador y conectar los distintos módulos y periféricos externos.

La placa también incorpora un regulador de alimentación, indicadores LED y pulsadores de usuario y reinicio, facilitando las tareas de desarrollo y verificación del funcionamiento.

### 2.4.2 Sensores

El sistema incorpora distintos dispositivos de medición destinados a adquirir información sobre las condiciones ambientales y el estado de los tanques. Las señales obtenidas son procesadas por el microcontrolador para realizar las tareas de seguimiento y control correspondientes.

A continuación, se describen los principios de funcionamiento y las características principales de cada uno de los dispositivos utilizados.

#### 2.4.2.1 Sensor de temperatura y humedad (DHT22)

Para la medición de temperatura y humedad relativa del ambiente se utiliza el sensor digital DHT22 (AM2302). Este dispositivo integra dos elementos de sensado: un termistor para la medición de temperatura y un sensor capacitivo para determinar la humedad relativa.

El principio de medición de temperatura se basa en la variación de la resistencia eléctrica del termistor en función de la temperatura. Por otro lado, la medición de humedad se realiza mediante un elemento capacitivo cuya capacidad eléctrica varía de acuerdo con la cantidad de humedad absorbida por su material dieléctrico.

El dispositivo incorpora un circuito integrado encargado de acondicionar las señales, realizar las conversiones correspondientes y transmitir los resultados mediante una única salida. De esta manera, no se requiere utilizar las entradas analógicas del microcontrolador.

La comunicación con el STM32 se realiza mediante una línea digital bidireccional. El microcontrolador interpreta esta información y obtiene las mediciones de temperatura y humedad relativa para su posterior procesamiento.

#### 2.4.2.2 Sensor de iluminación (fotorresistor)

Para la medición de la intensidad luminosa se utiliza una fotorresistencia. Se trata de un componente cuya resistencia eléctrica varía en función de la cantidad de luz incidente sobre su superficie fotosensible.

Debido a que el dispositivo presenta una variación resistiva y no entrega directamente una tensión proporcional a la iluminación, se implementa un divisor resistivo que permite obtener una señal de tensión analógica medible por el conversor ADC del STM32.

La tensión de salida depende de la resistencia de la fotorresistencia y de la resistencia fija utilizada en el divisor. A partir de la conversión analógico-digital, el microcontrolador obtiene un valor numérico que permite establecer una relación con las condiciones de iluminación del ambiente.

Este dispositivo se utiliza para supervisar las condiciones de iluminación y proporcionar información a la lógica de control del sistema.

#### 2.4.2.3 Simulación de la medición de pH mediante potenciómetro

Para la implementación y validación de la adquisición de la variable pH se utiliza un potenciómetro de 100 kΩ como elemento de simulación de la señal proveniente de un sensor de pH.

En una implementación definitiva, la medición de pH se realiza mediante un electrodo cuyo potencial eléctrico varía en función de la actividad de los iones hidrógeno presentes en la solución. Esta señal requiere una etapa de acondicionamiento adecuada antes de ser adquirida por el microcontrolador.

En el prototipo desarrollado, el potenciómetro permite generar manualmente una tensión analógica variable, simulando la señal de salida que entregaría una etapa de acondicionamiento de un sensor de pH.

El componente se conecta formando un divisor de tensión, con sus extremos vinculados a la alimentación y a masa, mientras que el terminal central se conecta a una entrada analógica del STM32. De esta manera, al modificar la posición del cursor se obtiene una tensión variable dentro del rango de alimentación establecido.

El conversor ADC de 12 bits del microcontrolador digitaliza dicha tensión, generando un valor comprendido entre 0 y 4095, que posteriormente puede asociarse a un valor de pH dentro del rango de operación definido por el sistema.

Es importante destacar que este dispositivo no realiza una medición real del pH, sino que permite verificar el funcionamiento de la adquisición analógica, el procesamiento de la variable y la respuesta de la lógica de control ante diferentes valores simulados.

#### 2.4.2.4 Sensores ultrasónicos de nivel

Para determinar el nivel de líquido presente en los tanques se utilizan sensores ultrasónicos de distancia. Estos dispositivos permiten realizar mediciones sin contacto directo con el líquido, evitando la necesidad de introducir elementos de medición en su interior.

Su principio de funcionamiento se basa en la emisión de ondas acústicas de alta frecuencia y la detección de su reflexión sobre una superficie. El sensor emite un pulso ultrasónico que se propaga por el aire hasta alcanzar la superficie del líquido. Una vez reflejada, la onda retorna al receptor del dispositivo.

Midiendo el tiempo transcurrido entre la emisión y la recepción del pulso, es posible calcular la distancia entre el sensor y la superficie del líquido mediante la expresión:


$d = \frac{c \cdot t}{2}$


donde:

- (d) es la distancia entre el sensor y la superficie del líquido.
- (c) es la velocidad de propagación del sonido en el aire.
- (t) es el tiempo transcurrido entre la emisión y la recepción del pulso.

Conociendo la distancia entre el sensor y el fondo del tanque, el microcontrolador puede determinar la altura del líquido mediante:


$h=H-d$


donde (H) representa la distancia entre la ubicación del sensor y el fondo del tanque, mientras que (h) corresponde a la altura de líquido contenida.

La información obtenida permite supervisar el nivel de los depósitos, verificar la disponibilidad de líquido para las operaciones de dosificación y detectar condiciones de nivel insuficiente.

La adquisición de las mediciones se realiza mediante señales digitales: el microcontrolador inicia cada medición mediante una señal de disparo y posteriormente mide la duración del pulso de respuesta, cuyo ancho es proporcional a la distancia detectada.


### 2.4.3 Actuadores

[COMPLETAR]

### 2.4.4 Interfaz y comunicación

El sistema incorpora distintos dispositivos destinados a facilitar la interacción con el usuario, proporcionar información sobre su estado de funcionamiento y permitir la comunicación inalámbrica con una aplicación móvil. Estos elementos comprenden una pantalla LCD, pulsadores de control, un indicador sonoro y un módulo de comunicación Bluetooth.

#### 2.4.4.1 Pantalla LCD y adaptador I²C

Para la visualización local de información se utiliza una pantalla LCD de 16 columnas por 2 filas, modelo WC1602A, compatible con el controlador HD44780. Este dispositivo permite presentar mensajes de estado, valores medidos por los sensores, opciones de configuración y notificaciones de fallas.

Para reducir la cantidad de conexiones necesarias con el microcontrolador, se incorpora un módulo adaptador con expansor de entradas y salidas PCF8574T.

El PCF8574T es un circuito integrado que proporciona ocho terminales de entrada/salida digitales controlables mediante una interfaz de comunicación I²C. En esta aplicación, sus salidas se utilizan para gestionar las señales de control y datos de la pantalla LCD, permitiendo realizar las transferencias en modo de 4 bits.

La comunicación entre el STM32 y el adaptador se realiza mediante la interfaz I²C1, utilizando los terminales PB6 (SCL) y PB7 (SDA), configurados a una frecuencia de reloj de 100 kHz. De esta manera, la conexión entre ambos dispositivos requiere únicamente cuatro conductores: alimentación, masa y las dos líneas de comunicación.

La incorporación de este adaptador simplifica el conexionado del sistema y reduce la cantidad de terminales GPIO requeridos, permitiendo destinar dichos recursos a otros periféricos.

#### 2.4.4.2 Pulsadores de interacción

Para permitir la interacción directa del usuario con el sistema se incorporan pulsadores conectados a entradas digitales del microcontrolador.

Estos dispositivos permiten navegar por los menús de la interfaz, seleccionar opciones, confirmar operaciones y modificar parámetros durante el proceso de configuración (`SET_UP`). Asimismo, permiten realizar las acciones correspondientes a la operación manual del sistema.

El microcontrolador detecta las transiciones de estado de las entradas digitales asociadas a los pulsadores y procesa los eventos correspondientes dentro de la lógica de control.

Las entradas requieren una configuración eléctrica que establezca niveles lógicos definidos tanto durante la activación como durante el reposo del pulsador.&#x20;

#### 2.4.4.3 Indicador sonoro&#x20;

El sistema incorpora un buzzer como dispositivo de señalización acústica, destinado a advertir al usuario sobre determinadas condiciones de funcionamiento.

Su accionamiento se encuentra bajo el control del microcontrolador, que genera la señal eléctrica necesaria para activar el dispositivo cuando se producen los eventos previstos por la lógica de control.

Entre sus aplicaciones principales se encuentra la señalización de condiciones de falla y la generación de avisos durante la interacción con el usuario. De esta manera, complementa la información presentada visualmente mediante la pantalla LCD, permitiendo advertir determinadas situaciones incluso cuando el usuario no se encuentra observando directamente la interfaz.

#### 2.4.4.4 Módulo de comunicación Bluetooth HC-05

Para implementar la comunicación inalámbrica con la aplicación móvil se utiliza un módulo Bluetooth HC-05. Este dispositivo permite establecer una conexión inalámbrica con otros equipos compatibles y transmitir información mediante un enlace serie transparente.

El módulo utiliza tecnología Bluetooth clásica, que permite emular una conexión serie UART a través de un enlace inalámbrico. De esta manera, los datos enviados por el microcontrolador mediante la interfaz UART son transmitidos al dispositivo móvil, sin necesidad de implementar directamente los protocolos de comunicación Bluetooth en el firmware.

La conexión con el STM32 se realiza mediante las señales de transmisión y recepción serie (TX y RX), junto con las conexiones de alimentación y masa. La transmisión y recepción de datos se efectúan de manera asíncrona, utilizando una velocidad de comunicación configurable.

En la arquitectura implementada, el canal de comunicación se utiliza exclusivamente para transmitir información desde el microcontrolador hacia la aplicación móvil. Los datos enviados incluyen las variables medidas por los sensores, el modo de funcionamiento y las notificaciones correspondientes a eventos relevantes del sistema.

La utilización de este módulo permite incorporar una interfaz de monitoreo remoto sin modificar la lógica principal de control. Asimismo, la comunicación inalámbrica constituye una funcionalidad complementaria, por lo que la operación del sistema no depende de la existencia de una conexión Bluetooth activa.


### 2.4.5 Alimentación

[COMPLETAR]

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

La Tabla 4 resume los requisitos de programación del proyecto y su implementación.

| Requisito | Aplicación en el proyecto |
| :-- | :-- |
| Bare Metal, Event-Triggered System | Sin sistema operativo. Las tareas reaccionan a los eventos de los botones, los DIPs y el pulsador, a las lecturas de los sensores y a los tiempos. |
| Estructurada y modular | Un módulo por función: `task_sensor`, `task_system`, `task_actuator`, `task_display` y `task_comm`. |
| Ejecutor cíclico, 1 vuelta < 1 mS | `app_update()` recorre las tareas en cada tick. Se mide NOE, LET, BCET y WCET de cada tarea. |
| Tick de 1 mS | `HAL_SYSTICK_Callback()` incrementa un contador de ticks pendientes. |
| Tareas no bloqueantes | Cada tarea hace una porción de trabajo por tick, sin `delay()` bloqueantes. |
| Modelos, diagramas de estado e interfaces | Máquinas de estado de los modos y de los menús, modeladas en Itemis Create y codificadas en C. Interfaces con colas, estructuras y arrays de estructuras. |
| Menú interactivo | Menús MANUAL y SET_UP en el LCD, navegables con NEXT, OK y BACK. |
| Al menos dos modos de operación | APAGADO, AUTOMÁTICO, MANUAL, SET_UP y FALLA. |
| Periférico I2C | LCD 16x2 con PCF8574. |
| Polling, interrupciones o DMA | ADC por DMA o por polling. UART del HM-10 por interrupción o DMA. DIP switches, boton pulsador y otros botones por polling con antirrebote. |
| Cálculo de volumen | Volumen entregado = sección del tanque por la diferencia de altura medida + offset. |
| Configuración en Flash con CRC | Guarda los umbrales, los niveles mínimos y los volúmenes de dosis, y valida el contenido al arrancar. La escritura bloquea la CPU y rompe el límite de 1 mS, por lo que solo se hace al salir de SET_UP y únicamente si el usuario confirmó algún cambio. Se documenta como excepción del WCET. |
| Resolución de modos por prioridad | Aplica la Tabla 2 en cada vuelta, con salida automática de FALLA. |
| Dosificación con control de volumen | Abre la válvula hasta entregar el volumen pedido y la cierra. |
| Transmisión de estado y registro | Envía por UART al HM-10 líneas de texto con el modo, las lecturas y los avisos. |
| Registro (*logger*) | Salida por UART o semihosting para depuración y mediciones. |

*Tabla 4: Requisitos de programación y funcionalidades adicionales implementadas.*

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

El sistema tiene cinco modos: APAGADO, SET_UP, FALLA, MANUAL y AUTOMÁTICO. Como pueden darse varias de estas condiciones a la vez, en cada vuelta del ejecutor se decide el modo actual utilizando un orden de prioridad. En la Tabla 2 se muestra ese orden, y la incluimos porque define qué pasa cuando, por ejemplo, el usuario está configurando y se vacía un tanque.

| Prioridad | Condición | Modo resultante |
| :-: | :-- | :-- |
| 1 | DIP de encendido en OFF | APAGADO |
| 2 | Pulsador SET_UP enclavado | SET_UP |
| 3 | Algún tanque por debajo del nivel mínimo | FALLA |
| 4 | DIP MAN/AUTO en nivel bajo | MANUAL |
| 4 | DIP MAN/AUTO en nivel alto | AUTOMÁTICO |

*Tabla 2: Prioridad de los modos de operación.*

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

[COMPLETAR]

Definir los instrumentos de medición, condiciones de ensayo, criterios de aceptación y resultados esperados.

## 4.2 Ensayos del subsistema de sensores

### 4.2.1 Medición analógica mediante ADC

[COMPLETAR]

Ensayos con potenciómetro y LDR. Comparación entre valores de entrada y valores procesados.

### 4.2.2 Sensor DHT22

[COMPLETAR]

Ensayos de temperatura y humedad, precisión, estabilidad y tiempos de adquisición.

### 4.2.3 Sensores ultrasónicos

[COMPLETAR]

Ensayos de distancia y nivel de los dos tanques. Error de medición y repetibilidad.

## 4.3 Ensayos de actuadores

### 4.3.1 Válvulas solenoides

[COMPLETAR]

Verificación de apertura, cierre y dosificación por volumen.

### 4.3.2 Ventilador y lámpara

[COMPLETAR]

Verificación de las condiciones de activación y desactivación.

## 4.4 Ensayos de modos de operación y seguridad

[COMPLETAR]

Verificar los cinco modos, prioridades, transiciones, fallas y recuperación.

## 4.5 Ensayos de interfaz y comunicación

[COMPLETAR]

Verificar LCD, botones, antirrebote, menús, buzzer y transmisión BLE.

## 4.6 Ensayos de integración

[COMPLETAR]

Presentar ensayos del sistema completo, fotografías y resultados.

**Video demostrativo:** [Incluir enlace al video del prototipo funcionando.] [COMPLETAR]

## 4.7 Análisis temporal del firmware

### 4.7.1 Medición del WCET de cada tarea

[COMPLETAR]

Presentar la metodología de medición y los resultados para `task_sensor`, `task_system`, `task_actuator`, `task_display` y `task_comm`.

### 4.7.2 Tiempo de ejecución del ejecutor cíclico

[COMPLETAR]

Analizar el tiempo total de cada vuelta y verificar el requisito de 1 ms.

### 4.7.3 Factor de utilización de CPU

[COMPLETAR]

Presentar el cálculo del factor de utilización y discutir el margen temporal disponible.

### 4.7.4 Escritura en memoria Flash

[COMPLETAR]

Medir y documentar el tiempo de escritura como excepción al presupuesto temporal.

## 4.8 Análisis de utilización de memoria

### 4.8.1 Ocupación de memoria Flash

[COMPLETAR]

Incluir salida de Console y Build Analyzer.

### 4.8.2 Ocupación de memoria RAM

[COMPLETAR]

Describir las secciones text, data, bss y demás regiones informadas por el compilador.

### 4.8.3 Análisis de capacidad disponible

[COMPLETAR]

Comparar la ocupación obtenida con la capacidad total de la memoria del microcontrolador.

## 4.9 Consumo eléctrico

### 4.9.1 Consumo de la línea de 3,3 V

[COMPLETAR]

Medición de tensión y corriente.

### 4.9.2 Consumo de la línea de 5 V

[COMPLETAR]

Medición de tensión y corriente.

### 4.9.3 Comparación entre funcionamiento normal y bajo consumo

[COMPLETAR]

Incluir tablas y gráficos comparativos, explicando el procedimiento de medición.

## 4.10 Verificación de requisitos

[COMPLETAR]

Presentar una matriz de cumplimiento que relacione cada requisito original con su implementación y evidencia de verificación.

---

# Capítulo 5: Conclusiones

## 5.1 Resultados obtenidos

[COMPLETAR]
Resumir los objetivos alcanzados, funcionalidades implementadas y resultados de los ensayos.

## 5.2 Dificultades y decisiones de diseño

[COMPLETAR]

Discutir los principales inconvenientes técnicos, económicos y temporales encontrados durante el desarrollo y cómo fueron resueltos.

## 5.3 Trabajo futuro

[COMPLETAR]

Proponer ampliaciones posibles.

---

# Capítulo 6: Uso de herramientas de inteligencia artificial

## 6.1 Herramientas utilizadas

[COMPLETAR]

## 6.2 Aplicaciones durante el desarrollo

[COMPLETAR]

## 6.3 Validación de los resultados

[COMPLETAR]

---

# Capítulo 7: Bibliografía y referencias

[COMPLETAR]

Incluir las referencias bibliográficas.


---

# Anexos

[COMPLETAR]
