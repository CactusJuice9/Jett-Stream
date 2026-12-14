# Jett-Stream
<img width="480" height="393" alt="Image" src="Images/guide-01.png" />
A tool to help connect your Hot Octopuss Jett to the OSR/TCode ecosphere, and (with the Jett-Stream firmware) to the Lovense Remote app at the same time.

> [!WARNING]
> **Warning: This modification takes away any safety/ fail safes the original device has. I am not responsible for any damaged devices and other harm that comes with homebrewed electronics(Overheating, Fires, etc.).**

This device utilizes T- Code…
Created by [Tempest For the OSR-2, SR-6, and other DIY toys](https://patreon.com/tempestvr)

The guide works with the Jett-Stream firmware (see below) or [Khrull’s TCodeESP32 Firmware](https://www.patreon.com/Khrull)

Heavy inspiration (Pretty much a complete copy lol) of TidyPrints’ PD Tigger created for his SR6 Tray + Holder is used. [Find them here (TidyPrints Patreon)](https://www.patreon.com/TidyPrints)

# <ins>Jett-Stream firmware</ins>

The Jett-Stream has its own ESP32 firmware (in [Firmware/](Firmware/README.md)) that lets **two worlds control it at the same time**:

* **Lovense Remote app** over Bluetooth: the Jett-Stream shows up as a Lovense **Edge** (two motors, controlled separately) or **Diamo** (one control for both motors). App control, patterns and Lovense long-distance control all work.
* **TCode / MultiFunPlayer** over WiFi (`ws://tcode.local/ws` or UDP port 8000) or USB, at the same addresses TCodeESP32 uses, so existing MultiFunPlayer setups keep working.

Whichever sends the latest command drives the motors, so there's nothing to switch or reboot. A setting, or an optional hardware switch, can lock out one side.

A small web page at **http://tcode.local** shows what is happening and has every setting:

* **Lovense tab:** pick the toy, see live motor output, test the motors, and tune the feel per motor: a power range slider (skips the dead zone where the Jett's motors don't spin), scale and offset.
* **TCode tab:** connection addresses and live output. TCode is passed through raw, so range, scale and offset are set in MultiFunPlayer.
* **System tab:** WiFi, pins, source lock, and firmware updates straight from the browser.

<img src="Images/firmware-lovense.png" width="49%" alt="Jett-Stream web page, Lovense tab"> <img src="Images/firmware-tcode.png" width="49%" alt="Jett-Stream web page, TCode tab">

Prefer Khrull's TCodeESP32? That still works too; see step 12.

# <ins>What you will need…</ins>

**Tools**
* Multimeter
* Soldering Iron
* 3D printer

**Printed Parts**
[Find the STLs here](https://github.com/CactusJuice9/Jett-Stream/tree/main/STL%20Print%20Files)
* 1x $\color{#0000FF}{Jett\ Stream\ Body}$
* 1x $\color{#FFFF00}{Jett\ Stream\ Lid}$
* 1x $\color{#00FF00}{Jett\ Stream\ Buck\ Mount}$
* 1x $\color{#FF0000}{Jett\ Stream\ PD\ Clamp}$

<img width="525" height="331" alt="Image" src="Images/guide-02.png" />

> [!NOTE]
>Alternative Body and Lid avalible to have the 2.5mm jack mounting holes completely on the body rather than split between the body and lid.

**Other Items**
| Item (#)                                                        | Example Purchase Link                                                                          |
|-----------------------------------------------------------------|------------------------------------------------------------------------------------------------|
| Heat Shrink (x4)                                                |                                                                                                |
| 18-22 AWG Wire                                                  |                                                                                                |
| Female Dupont wires  (x4)                                       |                                                                                                |
| M3x5x4 Heat Set Inserts (x4)                                    |                                                                                                |
| M2 x 4mm bolt (x2)                                              |                                                                                                |
| M2 x 8mm bolt (x4)                                              |                                                                                                |
| M3 x 8mm bolt (x4)                                              |                                                                                                |
| USB-C Power Delivery (9v compatible) (x1)                       | https://www.amazon.com/Charger-Anker-Compact-Foldable-Included/dp/B0C1FZWT8M                   |
| 3M VHB double sided tape (or other strong adhesive) $\color{#F527E0 }{(*Optional)}$             |                                                                                                |
| 2.5mm Mono Audio Panel Mount Snap-In (x2)                       |                                                                                                |
| Type-C PD3.0 QC 9V Trigger Board (x1)<br><br>(11.5mm x 21.5 mm) | https://www.amazon.com/Trigger-Voltage-Housing-Household-Electronics/dp/B0F23KSYQ5             |
| MX1616H Dual H-Bridge DC Stepper (x1)<br><br>(21mm x 24.7mm)            | https://www.amazon.com/Aideepen-Driver-H-Bridge-Replace-Stepper/dp/B075S368Y2                  |
| Mini MP1584EN DC-DC Buck Converter $\color{#F527E0 }{(*Optional)}$ (x1)<br><br>(22mm x 17mm)                         | https://www.amazon.com/MP1584EN-DC-DC-Converter-Adjustable-Module/dp/B01MQGMOKI                |
| ESP32 DevKit Clone (x1)<br><br>(29mm x  51.75mm)                    | https://www.amazon.com/ELEGOO-ESP-WROOM-32-Development-Bluetooth-Microcontroller/dp/B0D8T53CQ5 |
| 2.5mm Male Plug to Bare Wire Open End TS 2 Pole Mono Plug Jack (Optional)                    | https://www.amazon.com/2-5mm-Connector-Audio-Cable-Repair/dp/B08Z736R5D              |

# Build Guide

<img width="493" height="310" alt="Image" src="Images/guide-03.png" />

In most audio applications when dealing with a mono TS(Tip Sleeve) cable the Sleeve is ground and the Tip is audio/power (See IMG below)

<img width="145" height="165" alt="Image" src="Images/guide-04.png" />

The Original Hot Octopuss Jett is wired in reverse to what you would typically see in audio (Tip - / Sleeve +). This leaves you with two options, Wire the Snap-in Mount like audio with TS polarized correctly or wire it flipped. 

In the wire diagram above I wired polarity to traditional audio rather than what the Jett uses. Because of this I wired the Dual H-Bridge DC Stepper on PWM IN2 & IN4. These pins drive the motors in reverse giving us our desired polarity. 

Alternatively you can wire the Dual H-Bridge DC Stepper output forward with IN1 & IN3 and just wire the 2.5mm Mono Audio Panel Mount Snap-In with a flipped polarity (Short leg negative/Long leg positive)

$\color{#F527E0}{*The\ buck\ converter\ is\ optional\ if\ you\ have\ your\ PD\ trigger\ set\ to\ supply\ 5V.}$  
$\color{#F527E0}{You\ can\ wire\ straight\ from\ the\ PD\ trigger;for\ example,\ on\ the\ trigger\ I\ use,\ by\ leaving\ all\ pins}$  
$\color{#F527E0}{(9V,\ 12V,\ 15V,\ 20V)\ unbridged\ to\ get\ 5V.Even\ though\ it\ is\ unneeded\ for\ the\ Jett,}$  
$\color{#F527E0}{it\ can\ be\ handy\ for\ powering\ other\ vibrators\ that\ require\ more\ voltage,\ so\ it\ is\ a\ good\ option\ to\ have.}$
$\color{#F527E0}{If\ you\ decide\ that\ you\ are\ not\ interested\ in\ the\ buck\ converter,\ just\ wire\ straight\ through\ it\ in\ the\ build\ diagram.}$

> [!CAUTION]
> VOLTAGE TO/FROM THE BUCK CONVERTER & INTO ESP32/H-BRIDGE SHOULD ALWAYS BE WIRED IN CORRECT POLARITY

> [!NOTE]
> If you are unfamiliar with the ESP32 you may want to start with step 12 first to ensure the firmware is uploaded correctly before continuing.


1. Start by taking your PD trigger and bridge the 9V pin. Power the PD trigger and confirm the 9V voltage with a multimeter.
$\color{#F527E0}{*If\ you\ are\ not\ using\ a\ DC-DC\ buck\ converter\ output\ to\ 5V\ (usually\ by\ not\ bridging\ anything)}$

<img width="99" height="175" alt="Image" src="Images/guide-05.png" />

2. Wire the PD trigger to your buck converter ensuring the USB-C PD trigger is wired to the input side of the buck converter (Usually an arrow showing direction on the bottom). Wire your 2 dupont connectors (for ESP32) and 2 extra wires (for H-bridge).
$\color{#F527E0}{*If\ you\ are\ not\ using\ a\ buck\ converter,\ just\ wire\ your\ two\ Dupont\ connectors}$
$\color{#F527E0}{(for\ the\ ESP32)\ and\ two\ extra\ wires\ (for\ the\ H-bridge)\ straight\ to\ the\ PD\ trigger\ (5V\ configuration).}$

<img width="373" height="185" alt="Image" src="Images/guide-06.png" />

3. Adjust your voltage out of your buck converter using the adjustment screw until you get to your desired voltage using a multimeter. I set mine to ≈ 5 V, however, I recommend you take your own readings out of the original Hot Octopuss Jett and use those values as over-voltage can damage the motors. This is where the optional 2.5mm Male Plug to Bare Wire would come in handy to measure the voltage out of the original Hot Octopuss Jett.

4. Apply tape to the Jett Stream Buck Mount
$\color{#F527E0}{*Skip\ this\ if\ you\ are\ not\ using\ a\ buck\ converter.}$

<img width="318" height="212" alt="Image" src="Images/guide-07.png" />

5. Mount the PD Tigger onto the Buck Mount and place the PD Trigger Clamp on top to secure it in place. Use a M2 x 4mm bolt to secure the clamp in place. Mount the buck converter onto the Buck Mount using the tape to fix it in place.
$\color{#F527E0}{*If\ you\ are\ not\ using\ a\ buck\ converter,\ mount\ the\ PD\ trigger\ (5V\ configuration)\ onto\ the\ mount\ and\ place\ the\ PD}$  
$\color{#F527E0}{trigger\ clamp\ on\ top\ to\ secure\ it\ in\ place. Use\ an\ M2\ x\ 4mm\ bolt\ to\ secure\ the\ clamp\ in\ place.}$

<img width="334" height="175" alt="Image" src="Images/guide-08.png" />

6. Wire the 2 extra H-Bridge wires from the buck $\color{#F527E0}{*(or\ PD\ trigger\ (5V\ configuration)\ if\ not\ using\ a\ buck)}$ to your H-Bridge. Also attach 2 female dupont cables to IN2 & IN4 (assuming using the same polarity/wire diagram I did) and wire a red & black wire pair to the motor-A and motor-B output. This image is a mess so be sure to consult the wire diagram.

<img width="310" height="327" alt="Image" src="Images/guide-09.png" />

7. Solder/secure your M3x5x4 Heat Set Inserts into the 3D printed Jett Body. then place the ESP32 in place upside down.

<img width="295" height="327" alt="Image" src="Images/guide-10.png" />

8. Place the Buck Mount on top of the ESP32 and secure both in place with x4  M2 x 8mm bolts. Secure the Dual H-Bridge DC Stepper with a M2 x 4mm bolt.

<img width="302" height="365" alt="Image" src="Images/guide-11.png" />

9. Place heat shrink over the motor-A and motor-B wire pairs and solder them to the 2.5mm snap-in female audio jacks. Then secure the heat shrinks with heat.

<img width="387" height="322" alt="Image" src="Images/guide-12.png" />

10. Attach your power dupont wire pair to GND and VIN. Then connect your H-bridge IN2 & IN4 to GPIO pin 18 & 19

<img src="Images/guide-13.png" width="25%">   <img src="Images/guide-14.png" width="49%"> 
> [!NOTE]
> Remember the ESP32 is mounted upside down
11. Wire manage the print making sure everything is inside the case except for the 2.5mm snap in jacks which can hand out the holes. Place the printed Lid on top of the Jett Stream Body and secure it with 4 M3 x 8mm bolts. Finally snap the 2.5mm jacks into their mounting holes.

<img width="350" height="286" alt="Image" src="Images/guide-01.png" />

12. Flash the firmware onto the ESP32. There are two options:

**Option A: Jett-Stream firmware (Lovense + TCode)**

Lets the Lovense Remote app (as a Lovense Edge or Diamo) **and** TCode / MultiFunPlayer control the Jett-Stream at the same time, with a web page at tcode.local for settings. The install guide is in [Firmware/README.md](Firmware/README.md). Motor pins 18 & 19 are already the defaults. Then continue with step 13.

**Option B: Khrull’s TCodeESP32 (TCode only)**

The Instruction guide and firmware for TCodeESP32 can be found at https://github.com/jcfain/TCodeESP32/releases. 

Flash the firmware onto the esp32 using the bottom usb c. The bottom usb c powers just the ESP32; use this one to upload firmware and connect the device via serial. The top device will power the motors and the ESP32 however doesn't have data pins connected to the ESP32. Once you have Khrull’s firmware this isn’t an issue as you can access the esp32 without it being connected to the computer.

 <img width="352" height="229" alt="Image" src="Images/guide-15.png" />
 
 Follow the install guide and set the device type to a T-Vibe. V0 (Vib 1) and V1 (Vib 2) should already be set as 18 & 19 in the T-Vibe device profile; if not set them.

<img width="550" height="300" alt="Image" src="Images/guide-16.png" />


The Original Jett signal works in square waves. Because this tool gives you so much more control than what was intended you will have to set your Min/Max Device Range to clip some of the device range that doesnt do anything. Also if you are using MultiFunPlayer you can set a scale multiplier so that actions become less likely to fall into the range that the Jetts motors don't activate at.

13. Connect the Jett and test the device via the ESP32 IP found in the firmware guide or at tcode.local ensuring V0 & V1 controls both motors. (With the Jett-Stream firmware, the test sliders are on the Lovense tab.)

---
Then you're all done! I would highly recommend checking out [MultiFunPlayer by Yoooi0](https://github.com/Yoooi0/MultiFunPlayer) if you haven't before. It's a great tool for hooking into applications and streaming platforms with TCode controlled devices.

Also check out Vibhub for a similar open source tool in a much cleaner form factor then what I could ever make. [Find it here](https://vibhub.io/)


### <sub>What else can I do with this?</sub>

<sub>This really is just a Buck converter and DC motor controller stuffed into a pretty box; Other than that it's the exact same as Tempest's T-Vibe. Thus, you can attach whatever Vibration Toy you want to it. You can remove the 2.5mm jacks all together if you want to use a different vibe bullet. You can make it into a Pogo pin connector, another random Molex Connector, or even just direct wire a different device right to the motor controller. All you have to do is adjust your voltage to whatever your new toy needs. Also remeber to drive your toy in the same polarity to whatever original deivce you are modding. This shouldnt matter as most DC motors can be driven forward and in reverse but its not worth finding out by frying your new toy. H-Bridge input IN1 & IN3 drive motors forward and IN2 & IN4 drive in reverse.</sub>


-CactusJuice

## License

MIT, see [LICENSE](LICENSE). Covers the firmware, build guide and print files.
