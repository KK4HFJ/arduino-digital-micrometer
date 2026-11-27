# Interfacing a Digital Micrometer to an Arduino (Mitutoyo Digimatic)

Read Mitutoyo Digimatic SPC output — micrometers, calipers, dial indicators, linear scales, and iGaging Origin series (which use the same cable and 52-bit stream) — into an Arduino. The original project binned gear sets from 3-point measurements and showed results on a VGA monitor through a 4D Systems uVGA-II.

Instructable: [Interfacing a Digital Micrometer to a Arduino & VGA Monitor](https://www.instructables.com/Interfacing-a-Digital-Micrometer-to-a-Microcontrol/)
Author: Steve Spence, KK4HFJ — <https://kk4hfj.com/>. Thanks to Mark Burmistrak (reader code) and Rei Vilo (uVGA).

## Contents

| Path | What it is |
|---|---|
| `firmware/DigimaticReader/DigimaticReader.ino` | Clean reader for any Uno/Nano/Mega: timeouts, frame checks, sign and units. Compiles in CI. |
| `legacy/digimatic_read_step3.ino` | Step 3 reader as published. |
| `legacy/micrometerGFX.ino` | Raw-reading sketch (Mega, output to uVGA on Serial3), from the attachments. |
| `legacy/micrometer_2.ino`, `legacy/micrometerGFXPro.ino` | Full gear-binning application with sampling, averaging and uVGA output, from the attachments. Kept as published. |

## Wiring

| Digimatic cable | Arduino |
|---|---|
| DATA | D2 |
| CLK | D3 |
| REQ | PN2222A collector; base via 10 kΩ from D5; emitter GND |
| Data button | D4 (10 kΩ pull-up to +5 V, or the internal pull-up) |
| GND | GND |

The gauge's lines are open-drain at about 1.5 V; the Arduino's internal pull-ups to 5 V on DATA/CLK work in practice (that's what the original does), but a 3.3 V board is gentler on the gauge.

## Frame format

13 nibbles, LSB first, read on each falling clock edge after REQ is pulled low:

| Nibble | Meaning |
|---|---|
| 1–4 | 0xF (sync) |
| 5 | sign: 0 = +, 8 = − |
| 6–11 | six BCD digits, most significant first |
| 12 | decimal point position (0–5) |
| 13 | unit: 0 = mm, 1 = inch |

## Review findings (published code)

| # | Issue | Effect | Fix |
|---|---|---|---|
| 1 | `while(digitalRead(clk) == …){}` with no timeout | Unplug the gauge (or switch it off) and the Arduino hangs until reset | 200 ms timeout, "no gauge" message |
| 2 | No frame checks | A glitch gives a wrong number with no warning — bad for go/no-go decisions | Sync nibbles, sign, BCD digits and decimal position all checked |
| 3 | Unit nibble read but not used | Inch readings print with no unit, easy to mistake for mm | Prints `in` or `mm` |
| 4 | Value built with `String` concatenation and `toInt()`, then divided as `float` | Heap churn in a loop that runs 10×/s; `float` has ~7 significant digits, fine for mm but marginal at 0.00005" | Integer digits, printed with exact decimal places |
| 5 | `String(mydata[8] + String(mydata[9] + String(mydata[10])))` | Works only because a byte converts to `StringSumHelper`; hard to read | Replaced (see 4) |
| 6 | uVGA-II (SGC) | Discontinued by 4D Systems; replaced by uVGA-III, which uses a different command set | Legacy code kept for reference; new reader is display-agnostic (serial out) |
| 7 | Yahoo Groups links (spc_dro, arduinohome) | Yahoo Groups shut down in 2020 | Protocol documented above |

## License

MIT — see [LICENSE](LICENSE).
