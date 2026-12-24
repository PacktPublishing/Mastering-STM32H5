<h1 align="center">
Mastering STM32H5, First Edition</h1>
<p align="center">This is the code repository for <a href ="https://www.packtpub.com/en-us/product/mastering-stm32h5-first-edition-9781811049211"> Mastering STM32H5, First Edition</a>, published by Packt.
</p>

<h2 align="center">
A Complete Hands-On Laboratory Series for the NUCLEO-H563ZI
</h2>
<p align="center">
Paul Warmuth</p>

<p align="center">
   <a href="https://www.amazon.com/s?k=9781811049211&crid=1D5YE9ATWEM52&sprefix=9781811049211%2Caps%2C646"><img width="32px" alt="Amazon" title="Get your copy" src="https://cdn-icons-png.flaticon.com/512/15466/15466027.png"/></a>
  &#8287;&#8287;&#8287;&#8287;&#8287;
</p>
<details open> 
  <summary><h2>About the book</summary>
<a href="https://www.packtpub.com/en-us/product/mastering-stm32h5-first-edition-9781811049211">
<img src="https://content.packt.com/B45184/cover_image_small.jpg" alt="Mastering STM32H5, First Edition" height="256px" align="right">
</a>

Mastering STM32H5 is the definitive hands-on laboratory series for the NUCLEO-H563ZI. Sixty-one progressive labs build a single CubeMX project from board bring-up through a fully concurrent ThreadX system with a TouchGFX dashboard.
Every peripheral is taught in polling, then interrupt, then DMA order — the same progression used in shipped products. Every lab ends with explicit pass/fail verification criteria, so you know the code works before moving on.
This volume covers I3C with Dynamic Address Assignment, CAN FD at automotive-grade timing, USB CDC/HID, Ethernet with SNTP time sync, OctoSPI execute-in-place, SHA-256 and ECDSA P-256 cryptographic acceleration, and full TrustZone Secure/Non-Secure partitioning.
The capstone stages run all peripherals concurrently under Azure RTOS ThreadX with a 24-hour stability target and a TouchGFX dashboard displaying live data.
*Email sign-up and proof of purchase required</details>
<details open> 
  <summary><h2>Key Learnings</summary>
<ul>

<li>Configure clocks, GPIO, and timers for STM32H5 applications</li>

<li>Build DMA data paths for communication and analog acquisition</li>

<li>Exchange data over UART, SPI, I2C, and I3C interfaces</li>

<li>Integrate CAN FD, USB, and Ethernet into connected firmware</li>

<li>Analyze concurrent ThreadX tasks with TraceX</li>

<li>Access external flash through OctoSPI memory-mapped operation</li>

<li>Apply TrustZone partitioning and ECDSA signature verification</li>

<li>Connect live peripheral data to a TouchGFX dashboard</li>

</ul>

  </details>

<details open> 
  <summary><h2>Chapters</summary>
     <img src="https://cliply.co/wp-content/uploads/2020/02/372002150_DOCUMENTS_400px.gif" alt="Mastering STM32H5, First Edition" height="556px" align="right">
<ol>

  <li>Board Bring-Up and Toolchain Validation</li>

  <li>Timers and PWM</li>

  <li>GPDMA — General-Purpose DMA</li>

  <li>UART, USART, and LPUART</li>

  <li>SPI and I2S</li>

  <li>I2C</li>

  <li>I3C</li>

  <li>CAN FD (FDCAN)</li>

  <li>USB Full-Speed</li>

  <li>Analog Peripherals</li>

  <li>ThreadX RTOS Integration</li>

  <li>Ethernet</li>

  <li>High-Speed Memory and Media Interfaces</li>

  <li>Security and TrustZone</li>

  <li>SAI Audio and Full-System ThreadX Capstone</li>

  <li>TouchGFX Dashboard</li>

</ol>

</details>


<details open>
  <summary><h2>Requirements for this book</h2></summary>

  This book is divided into 16 thematically grouped chapters. Each chapter builds on the previous one. Familiarity with GPDMA from *Chapter 3, GPDMA — General-Purpose DMA*, is assumed in every subsequent chapter, while the RTOS structure introduced in *Chapter 11, ThreadX RTOS Integration*, wraps all earlier peripheral work.

  Within each chapter, the recommended learning approach is:

  1. **Polling (blocking) first** — proves that the hardware works before adding complexity.
  2. **Interrupt-driven next** — verifies your IRQ configuration and callback structure.
  3. **DMA last** — introduces the production pattern and provides practical insight into the GPDMA architecture.

  **External hardware:** Some chapters require simple external components, such as pull-up resistors, an SPI memory chip, or a CAN transceiver. Each chapter specifies its hardware requirements.

  - Chapters 1–6 require only the NUCLEO-H563ZI board and jumper wires, using the STM32 internal pull-ups for I2C.
  - Chapter 7 (I3C) requires a second NUCLEO-H563ZI board to act as the bus target.
  - The board schematic is available from ST at [NUCLEO-H563ZI Board Schematic](https://www.st.com/resource/en/schematic_pack/mb1404-h563zi-c01-schematic.pdf). Consult it to verify pin assignments, solder bridge defaults, and connector pinouts.
  - *Appendix A* lists all required hardware items and identifies the chapter where each is first needed. The *Technical requirements* section of each chapter also lists its specific requirements.

  **Software requirements:** The software used throughout the book includes:

  - STM32CubeIDE (which includes STM32CubeMX)
  - STM32CubeProgrammer
  - A serial terminal

  These tools are available for Windows, macOS, and Linux.

  **Windows-only tools:** Two tools require a Windows environment:

  - TraceX — used in Chapters 11 and 15.
  - TouchGFX Designer — used in Chapter 16.

  If you use macOS or Linux, arrange access to a Windows environment before reaching these chapters' practical exercises.

</details>
    


<details> 
  <summary><h2>Get to know Authors</h2></summary>

_Paul Warmuth_ Paul Warmuth is an electrical engineer with a B.S. from the University of Minnesota and the author of the Embedded Mastery Series, published by Angry Pixie Electronics. His books explore microcontroller peripherals through laboratory exercises that progress toward integrated applications. He also develops Holarch, a browser-based model-based systems engineering application. His companion resources provide code listings, bench notes, silicon errata, and HAL workarounds to support readers working on hardware.



</details>
<details>
  <summary><h2>License</h2></summary>

  The original code in this repository is licensed under the MIT License (see LICENSE).

  This repository also includes third-party components, which remain under their own licenses as stated in their source files:

  - STMicroelectronics STM32CubeH5 HAL, CMSIS and device files
  - Microsoft Azure RTOS ThreadX (now Eclipse ThreadX)
  - STMicroelectronics TouchGFX

  These third-party components are not covered by the MIT License. Their use is subject to the terms of their respective licenses.

</details>
<details> 
  <summary><h2>Other Related Books</h2></summary>
<ul>

  <li><a href="https://www.packtpub.com/en-us/product/zephyr-rtos-cookbook-first-edition-9781807429171">Zephyr RTOS Cookbook, First Edition</a></li>

  <li><a href="https://www.packtpub.com/en-us/product/hands-on-rtos-with-microcontrollers-second-edition-9781803237725">Hands-On RTOS with Microcontrollers, Second Edition</a></li>
 
</ul>

</details>
