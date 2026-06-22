# PSOC&trade; Edge MCU: Smartwatch demo using LVGL

:warning: <mark style="background-color: orange">*This is an internal preview version. Example might be under development, and is not suitable for release.*</mark>

Deployed from GitLab pipeline: https://gitlab.intra.infineon.com/wpp/ce/mtb/mtb-example-psoc-edge-gfx-lvgl-smartwatch/-/pipelines/4486820

Preview build: preview-v2.0.0.564

MTB tools version: 3.6.0.17979

BSP version (KIT_PSE84_EVAL_EPC2): 1.0.0.364

Assets used (BSP, MW, libraries): 

**proj_cm33_s**
- async-transfer: 1.0.0.366 latest-v1.X release-v1.0.0
- bt-fw-ifx-cyw55500a1: latest-v2.X release-v2.2.0
- cmsis: 6.1.0.171 latest-v6.X release-v6.1.0
- core-lib: 1.5.0.527 latest-v1.X release-v1.5.0
- core-make: latest-v3.X release-v3.7.0
- device-db: 4.29.0.9102 release-v4.29.0
- mtb-dsl-pse8xxgp: 1.0.0.744 latest-v1.X release-v1.0.0
- mtb-ipc: 1.0.0.813 latest-v1.X release-v1.0.0
- mtb-srf: 1.0.0.1027 Explorer_ES100_RC1.1 latest-v1.X release-v1.0.0
- se-rt-services-utils: 1.2.0.1210 latest-v1.X release-v1.2.0

**proj_cm33_ns**
- async-transfer: 1.0.0.366 latest-v1.X release-v1.0.0
- bt-fw-ifx-cyw55500a1: latest-v2.X release-v2.2.0
- cmsis: 6.1.0.171 latest-v6.X release-v6.1.0
- core-lib: 1.5.0.527 latest-v1.X release-v1.5.0
- core-make: latest-v3.X release-v3.7.0
- device-db: 4.29.0.9102 release-v4.29.0
- mtb-dsl-pse8xxgp: 1.0.0.744 latest-v1.X release-v1.0.0
- mtb-ipc: 1.0.0.813 latest-v1.X release-v1.0.0
- mtb-srf: 1.0.0.1027 Explorer_ES100_RC1.1 latest-v1.X release-v1.0.0
- se-rt-services-utils: 1.2.0.1210 latest-v1.X release-v1.2.0

**proj_cm55**
- display-amoled-co5300: 1.0.0.213 latest-v1.X release-v1.0.0
- display-dsi-waveshare-4-3-lcd: 1.0.0.51 latest-v1.X release-v1.0.0
- freertos: 10.6.2.1073 latest-v10.X release-v10.6.2
- v9.2.0: v9.2.0
- retarget-io: latest-v1.X release-v1.8.0
- touch-ctp-ft5406: 1.0.0.18 latest-v1.X release-v1.0.0
- touch-ctp-ft6146-m00: 1.0.0.126 latest-v1.X release-v1.0.0
- abstraction-rtos: 1.11.0.1719 latest-v1.X release-v1.11.0
- async-transfer: 1.0.0.366 latest-v1.X release-v1.0.0
- bt-fw-ifx-cyw55500a1: latest-v2.X release-v2.2.0
- clib-support: 1.7.0.835 latest-v1.X release-v1.7.0
- cmsis: 6.1.0.171 latest-v6.X release-v6.1.0
- core-lib: 1.5.0.527 latest-v1.X release-v1.5.0
- core-make: latest-v3.X release-v3.7.0
- device-db: 4.29.0.9102 release-v4.29.0
- mtb-dsl-pse8xxgp: 1.0.0.744 latest-v1.X release-v1.0.0
- mtb-ipc: 1.0.0.813 latest-v1.X release-v1.0.0
- mtb-srf: 1.0.0.1027 Explorer_ES100_RC1.1 latest-v1.X release-v1.0.0
- se-rt-services-utils: 1.2.0.1210 latest-v1.X release-v1.2.0

This code example highlights Infineon's comprehensive support for high-performance and low-power graphics applications on PSOC&trade; Edge MCU.
It showcases a Graphical User Interface (GUI) implementation of a smartwatch, primarily using a 1.43-inch round AMOLED display in 466*466 resolution. This code example also implements the emulation of the round smartwatch GUI in the same resolution on a 4.3 inch Raspberry Pi DSI display. If you do not have access to the 1.43-inch display, you can run this code example on the 4.3-inch one, which is widely available to purchase from the Raspberry-Pi ecosystem. This application demonstrates the ability to leverage the Graphics Processing Unit (GPU) for high-performance GUI rendering, as well as a CPU-rendered low-power always-on screen.

> **Note:** This application builds for the 4.3-inch display by default. 

   ```
   CONFIG_DISPLAY=RECTANGLE_4_3_INCH
   ```

  To build the application for the 1.43-inch display, set the following macro in *common.mk*:

   ```
   CONFIG_DISPLAY=ROUND
   ```

Both the displays are interfaced to the PSOC&trade; Edge MCU using Mobile Industry Processor Interface Display Serial Interface (MIPI DSI). The GUI is powered by LVGL and developed using SquareLine Studio UI editor.

   **Figure 1. Block diagram**

   ![](images/block-diagram.png) &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp; ![](images/block-diagram-7-inch.png)

**Figure 1** shows the block diagram summarizing the system setup of the smartwatch graphics application. 
The 1.43-inch display is interfaced using one-lane MIPI DSI in command mode whereas the 4.3-inch Raspberry-Pi display is interfaced using two-lane MIPI DSI in video mode.
Configuration data is sent to 4.3-inch display through the I2C lines during initialization.
The touch panel driver ICs of both the displays are interfaced using the I2C protocol for reading the touch coordinates. 
GPIOs are used for interfacing Interrupt and Reset lines of display and touch panels. 
The 4.3-inch display's touch panel interrupt line is not connected to the PSOC&trade; Edge Evaluation Kit. The touch data is polled by the firmware at regular intervals.
The firmware executes on the CM55 CPU. 

[View this README on GitHub.](https://github.com/Infineon/mtb-example-psoc-edge-gfx-lvgl-smartwatch)

[Provide feedback on this code example.](https://cypress.co1.qualtrics.com/jfe/form/SV_1NTns53sK2yiljn?Q_EED=eyJVbmlxdWUgRG9jIElkIjoiQ0UyMzg1NDEiLCJTcGVjIE51bWJlciI6IjAwMi0zODU0MSIsIkRvYyBUaXRsZSI6IlBTT0MmdHJhZGU7IEVkZ2UgTUNVOiBTbWFydHdhdGNoIGRlbW8gdXNpbmcgTFZHTCIsInJpZCI6Im1hanVtZGFyIiwiRG9jIHZlcnNpb24iOiIyLjAuMCIsIkRvYyBMYW5ndWFnZSI6IkVuZ2xpc2giLCJEb2MgRGl2aXNpb24iOiJNQ0QiLCJEb2MgQlUiOiJJQ1ciLCJEb2MgRmFtaWx5IjoiUFNPQyJ9)

See the [Design and Implementation](docs/design_and_implementation.md) for the functional description of this code example.

## Requirements

- [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) v3.6 or later (tested with v3.6)
- Board support package (BSP) minimum required version: 1.0.0
- Programming language: C
- Associated parts: All [PSOC&trade; Edge MCU](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/32-bit-psoc-edge-arm) parts


## Supported toolchains (make variable 'TOOLCHAIN')

- GNU Arm&reg; Embedded Compiler v14.2.1 (`GCC_ARM`) – Default value of `TOOLCHAIN`
- Arm&reg; Compiler v6.22 (`ARM`)
- IAR C/C++ Compiler v9.50.2 (`IAR`)
- LLVM Embedded Toolchain for Arm&reg; v19.1.5 (`LLVM_ARM`)


## Supported kits (make variable 'TARGET')

- [PSOC&trade; Edge E84 Evaluation Kit](https://www.infineon.com/KIT_PSE84_EVAL) (`KIT_PSE84_EVAL_EPC2`) – Default value of `TARGET`
- [PSOC&trade; Edge E84 Evaluation Kit](https://www.infineon.com/KIT_PSE84_EVAL) (`KIT_PSE84_EVAL_EPC4`)


## Hardware setup

This example uses the board's default configuration. See the kit user guide to ensure that the board is configured correctly.

Ensure the following jumper and pin configuration on board.
- BOOT SW must be in the HIGH/ON position
- J20 and J21 must be in the tristate/not connected (NC) position

### Supported displays and their electrical connections with the PSOC&trade; Edge E84 Evaluation Kit

1. **Waveshare 4.3 inch Raspberry Pi DSI 800*480 pixel display:** This display is supported by default <br>

   Connect the FPC 15-pin cable between the display connector and the PSOC&trade; Edge E84 evaluation kit's RPI MIPI DSI connector as shown in **Figure 1** <br>

   **Table 1: PSOC&trade; Edge E84 Evaluation Kit connections** 

   Display's connector | PSOC&trade; Edge E84 Evaluation Kit's connector
   --------------------|----------------------------------------
   DSI connector       | J38

   **Figure 1.  Display connection with PSOC&trade; Edge E84 evaluation kit**
   
   ![](images/display-kit-connection.png)

<br>
2. **1.43-inch 466*466 pixel round AMOLED display:** This setup requires rework on the PSOC&trade; Edge E84 Evaluation Kit, and the rework instructions are as follows:

   - **Remove:** R22, R23, R24, R25, R26, R27, R346, R362, R460

   - **Populate:** R28, R29, R30, R31, R32, R33, R461

   **Figure 3. Rework on the top side of the PSOC&trade; Edge E84 baseboard**

   ![](images/pse84_kit_round_disp_rework_1.png)

   **Figure 4. Rework on the bottom side of the PSOC&trade; Edge E84 baseboard**

   ![](images/pse84_kit_round_disp_rework_2.png)

   - Attach a wire from R383 to C207 as shown in **Figure 5** on the baseboard

   **Figure 5. Wire rework on the bottom side of the PSOC&trade; Edge E84 baseboard**

   ![](images/pse84_kit_round_disp_rework_3.png)

   Interface the display with the PSOC&trade; Edge E84 Evaluation Kit using the connections outlined in **Table 2**.<br>

   **Table 2: PSOC&trade; Edge E84 Evaluation Kit connections**

   Display's connector | PSOC&trade; Edge E84 Evaluation Kit's connector
   --------------------|----------------------------------------
   DSI connector       | J38
   Touch connector     | J37 

<br>

## Software setup

See the [ModusToolbox&trade; tools package installation guide](https://www.infineon.com/ModusToolboxInstallguide) for information about installing and configuring the tools package.

Install a terminal emulator if you do not have one. Instructions in this document use [Tera Term](https://teratermproject.github.io/index-en.html).

This example requires no additional software or tools.


## Operation

See [Using the code example](docs/using_the_code_example.md) for instructions on creating a project, opening it in various supported IDEs, and performing tasks, such as building, programming, and debugging the application within the respective IDEs.

1. Ensure that the 4.3-inch Raspberry-Pi TFT display/1.43-inch AMOLED display is connected to the board as per the [Hardware setup](#hardware-setup) section

2. Connect the board to your PC using the provided USB cable through the KitProg3 USB connector

3. Open a terminal program and select the KitProg3 COM port. Set the serial port parameters to 8N1 and 115200 baud

4. In the common makefile - _<application\>/common.mk_, add one of the following set of values in the variable `CONFIG_DISPLAY` to enable display and it's corresponding touch driver compilation for the selected display panel. The same information is mentioned in comments in the common makefile

   - **Waveshare 4.3-inch Raspberry Pi DSI LCD Display (MTB_DISPLAY_W4P3INCH) and it's touch panel (MTB_CTP_FT5406):**<br>
      `RECTANGLE_4_3_INCH`

   - **1.43-inch round AMOLED display (MTB_DISPLAY_CO5300) and it's touch panel (MTB_CTP_FT6146):**<br>
      `ROUND` <br> This is enabled by default

      > **Note:** From the above set, only one display and it's touch driver set should be enabled in the _common makefile_ at a time.

   **Example**:

    - To use the Waveshare 4.3-inch Raspberry Pi DSI LCD display:

      ```
      CONFIG_DISPLAY = RECTANGLE_4_3_INCH
      ```

      OR

   -  To use the 1.43 inch round display:

      ```
      CONFIG_DISPLAY = ROUND
      ```

5. Build the application

6. After programming, the application starts automatically. Confirm that "PSOC&trade; Edge MCU: Smartwatch Demo using LVGL" is displayed on the UART terminal

   **Figure 6. Terminal output on program startup**

   ![](images/tera-term-log.png)

7. The smartwatch application operates in three states - high-performance, low-power, and ultra-low power. <br> For the 1.43-inch round display, the application state is changed from high-performance to low-power and finally to ultra-low power after 10 seconds of inactivity. The application state can be brought back to high-performance by a simple touch activity. <br> For the 4.3-inch display, the state transition is done by pressing the USER BTN1 (SW2) on the kit

8. Observe that on start up, the display shows high-performance GUI for a Smartwatch. You can use the touch screen to perform various actions such as swiping up to see health screen and then music screen, clicking home button to go back to digital clock screen, swiping right to analog clock screen, click weather icon to show weather screen and finally swiping right in weather screen will change to forecast screen. The screenshots of the GUIs are shown in **Figure 7** and **Figure 8**

   **Figure 7. 4.3-inch high-performance UIs**

   ![](images/4_3_inch_hp_ui.png)

   **Figure 8. 1.43-inch high-performance UIs**

   ![](images/1_43_inch_hp_ui.png)

9. For 4.3-inch display, press the user button (SW2) to switch to the low-power state and show the "Always-ON" display. Press the button once again to enter the ultra-low power state and turn off the display

   **Figure 9. 4.3-inch Always-ON UI**

   ![](images/4_3_inch_always_on_ui.png)

10. For 1.43-inch, after 10 seconds of inactivity, the application state changes to low-power state and the "Always-ON" GUI of the Smartwatch is displayed as shown in **Figure 10**. After further 10 seconds of inactivity, the device enters the ultra-low power and the display is turned off

   **Figure 10. 1.43-inch Always-ON UI**

   ![](images/1_43_inch_always_on_ui.png)

## Related resources

Resources  | Links
-----------|----------------------------------
Application notes  | [AN235935](https://www.infineon.com/AN235935) – Getting started with PSOC&trade; Edge E84 MCU on ModusToolbox&trade; software <br> [AN239191](https://www.infineon.com/AN239191) - Getting Started with Graphics on PSOC&trade; Edge MCU
Code examples  | [Using ModusToolbox&trade;](https://github.com/Infineon/Code-Examples-for-ModusToolbox-Software) on GitHub
Device documentation | [PSOC&trade; Edge MCU datasheets](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/32-bit-psoc-edge-arm#documents) <br> [PSOC&trade; Edge MCU reference manuals](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/32-bit-psoc-edge-arm#documents)
Development kits | Select your kits from the [Evaluation board finder](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board)
Libraries  | [mtb-dsl-pse8xxgp](https://github.com/Infineon/mtb-dsl-pse8xxgp) – Device support library for PSE8XXGP <br> [retarget-io](https://github.com/Infineon/retarget-io) – Utility library to retarget STDIO messages to a UART port
Tools  | [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) – ModusToolbox&trade; software is a collection of easy-to-use libraries and tools enabling rapid development with Infineon MCUs for applications ranging from wireless and cloud-connected systems, edge AI/ML, embedded sense and control, to wired USB connectivity using PSOC&trade; Industrial/IoT MCUs, AIROC&trade; Wi-Fi and Bluetooth&reg; connectivity devices, XMC&trade; Industrial MCUs, and EZ-USB&trade;/EZ-PD&trade; wired connectivity controllers. ModusToolbox&trade; incorporates a comprehensive set of BSPs, HAL, libraries, configuration tools, and provides support for industry-standard IDEs to fast-track your embedded application development

<br>


## Other resources

Infineon provides a wealth of data at [www.infineon.com](https://www.infineon.com) to help you select the right device, and quickly and effectively integrate it into your design.


## Document history

Document title: *CE238541* - *PSOC&trade; Edge MCU: Smartwatch demo using LVGL*

 Version | Description of change
 ------- | ---------------------
 1.x.0   | New code example <br> Early access release
 2.0.0   | GitHub release

<br>


All referenced product or service names and trademarks are the property of their respective owners.

The Bluetooth&reg; word mark and logos are registered trademarks owned by Bluetooth SIG, Inc., and any use of such marks by Infineon is under license.

PSOC&trade;, formerly known as PSoC&trade;, is a trademark of Infineon Technologies. Any references to PSoC&trade; in this document or others shall be deemed to refer to PSOC&trade;.

---------------------------------------------------------

© Cypress Semiconductor Corporation, 2024-2025. This document is the property of Cypress Semiconductor Corporation, an Infineon Technologies company, and its affiliates ("Cypress").  This document, including any software or firmware included or referenced in this document ("Software"), is owned by Cypress under the intellectual property laws and treaties of the United States and other countries worldwide.  Cypress reserves all rights under such laws and treaties and does not, except as specifically stated in this paragraph, grant any license under its patents, copyrights, trademarks, or other intellectual property rights.  If the Software is not accompanied by a license agreement and you do not otherwise have a written agreement with Cypress governing the use of the Software, then Cypress hereby grants you a personal, non-exclusive, nontransferable license (without the right to sublicense) (1) under its copyright rights in the Software (a) for Software provided in source code form, to modify and reproduce the Software solely for use with Cypress hardware products, only internally within your organization, and (b) to distribute the Software in binary code form externally to end users (either directly or indirectly through resellers and distributors), solely for use on Cypress hardware product units, and (2) under those claims of Cypress's patents that are infringed by the Software (as provided by Cypress, unmodified) to make, use, distribute, and import the Software solely for use with Cypress hardware products.  Any other use, reproduction, modification, translation, or compilation of the Software is prohibited.
<br>
TO THE EXTENT PERMITTED BY APPLICABLE LAW, CYPRESS MAKES NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, WITH REGARD TO THIS DOCUMENT OR ANY SOFTWARE OR ACCOMPANYING HARDWARE, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.  No computing device can be absolutely secure.  Therefore, despite security measures implemented in Cypress hardware or software products, Cypress shall have no liability arising out of any security breach, such as unauthorized access to or use of a Cypress product. CYPRESS DOES NOT REPRESENT, WARRANT, OR GUARANTEE THAT CYPRESS PRODUCTS, OR SYSTEMS CREATED USING CYPRESS PRODUCTS, WILL BE FREE FROM CORRUPTION, ATTACK, VIRUSES, INTERFERENCE, HACKING, DATA LOSS OR THEFT, OR OTHER SECURITY INTRUSION (collectively, "Security Breach").  Cypress disclaims any liability relating to any Security Breach, and you shall and hereby do release Cypress from any claim, damage, or other liability arising from any Security Breach.  In addition, the products described in these materials may contain design defects or errors known as errata which may cause the product to deviate from published specifications. To the extent permitted by applicable law, Cypress reserves the right to make changes to this document without further notice. Cypress does not assume any liability arising out of the application or use of any product or circuit described in this document. Any information provided in this document, including any sample design information or programming code, is provided only for reference purposes.  It is the responsibility of the user of this document to properly design, program, and test the functionality and safety of any application made of this information and any resulting product.  "High-Risk Device" means any device or system whose failure could cause personal injury, death, or property damage.  Examples of High-Risk Devices are weapons, nuclear installations, surgical implants, and other medical devices.  "Critical Component" means any component of a High-Risk Device whose failure to perform can be reasonably expected to cause, directly or indirectly, the failure of the High-Risk Device, or to affect its safety or effectiveness.  Cypress is not liable, in whole or in part, and you shall and hereby do release Cypress from any claim, damage, or other liability arising from any use of a Cypress product as a Critical Component in a High-Risk Device. You shall indemnify and hold Cypress, including its affiliates, and its directors, officers, employees, agents, distributors, and assigns harmless from and against all claims, costs, damages, and expenses, arising out of any claim, including claims for product liability, personal injury or death, or property damage arising from any use of a Cypress product as a Critical Component in a High-Risk Device. Cypress products are not intended or authorized for use as a Critical Component in any High-Risk Device except to the limited extent that (i) Cypress's published data sheet for the product explicitly states Cypress has qualified the product for use in a specific High-Risk Device, or (ii) Cypress has given you advance written authorization to use the product as a Critical Component in the specific High-Risk Device and you have signed a separate indemnification agreement.
<br>
Cypress, the Cypress logo, and combinations thereof, ModusToolbox, PSoC, CAPSENSE, EZ-USB, F-RAM, and TRAVEO are trademarks or registered trademarks of Cypress or a subsidiary of Cypress in the United States or in other countries. For a more complete list of Cypress trademarks, visit www.infineon.com. Other names and brands may be claimed as property of their respective owners.