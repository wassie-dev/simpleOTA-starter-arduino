# SimpleOTA Starter Arduino

## What this repo is

This repository is a GitHub template for starting your own ESP32 Arduino project with [SimpleOTA](https://simpleota.com), a hosted service that delivers firmware updates to ESP32 boards over Wi-Fi. Rather than working in this repository directly, you click **Use this template** to make your own copy, add your SimpleOTA and Wi-Fi settings, and flash the board once over USB. From then on, pushing a version tag ships new firmware.

Your copy comes with three pieces that already work together:

- `simpleOTA-starter-arduino/` is an Arduino sketch that joins your Wi-Fi and uses the [SimpleOTAClient](https://github.com/wassie-dev/simpleOTAClient-Arduino) library to check SimpleOTA for new firmware, install it, and confirm it after the board restarts.
- `.github/workflows/firmware.yml` builds the sketch on every push to `main` and every pull request, and when you push a tag such as `v1.0.1` it uploads that build to your SimpleOTA project with [simpleOTA-actions](https://github.com/wassie-dev/simpleOTA-actions).
- `scripts/build.sh` builds the same firmware on your computer for the first USB flash.

The workflow installs SimpleOTAClient 1.3.0. It passes no signing key, so the upload is unsigned and the release is stored as `basic`.

## What you need

Before you start, have these ready:

- An ESP32 board with 4 MB of flash, because the partition scheme below is the 4 MB layout with two app slots.
- A USB cable that carries data, so the computer can see the board.
- A SimpleOTA account, which you can sign up for from the [getting started](https://wiki.simpleota.com/getting-started/) guide.
- Either the Arduino IDE or the Arduino CLI. The GitHub workflow uses Arduino CLI 1.5.1, but locally any current Arduino CLI is enough, because `scripts/build.sh` installs the ESP32 core and the library itself.

You will also collect a project ID, a registration token, and an API token, and the next section shows where each one appears in the dashboard.

## Create your repository

1. On GitHub, open this template repository and click **Use this template**, then **Create a new repository**.
2. Choose a name and create the repository.
3. Clone the repository you just created and move into it:

```bash
git clone https://github.com/YOU/YOUR-REPO.git
cd YOUR-REPO
```

The rest of this guide assumes you are in that clone.

## Create the SimpleOTA project

A project holds your devices, firmware, and tokens, so create one before you flash.

1. Open the SimpleOTA dashboard and click **Projects**, then **New project**.
2. Give the project a name, for example `Office thermostat`, and leave **Default framework** on **Arduino**.
3. Click **Save**. SimpleOTA generates the project's slug from the name and adds a random suffix, so you do not choose it. You cannot change the name or the slug after this, because the only way to do that is to delete the project, which deletes its devices and firmware too.

### Project ID

Open the project and find **Project ID**, the UUID under its name, with a copy button next to it. That UUID is what GitHub needs as the `SIMPLEOTA_PROJECT_ID` variable, and the slug is only a label for people.

It looks like `123e4567-e89b-12d3-a456-426614174000`. Copy yours, because you will paste it into GitHub later on the Variables tab.

### Registration token

The firmware carries a registration token, which the [registration and device tokens](https://wiki.simpleota.com/guides/device-tokens/) guide describes. It is the same for every board in the project and can only register a board. On its first check-in each board registers, receives a device token of its own, and stores that in NVS for every later check-in, so you never handle a device token yourself.

1. Open the project and click **Connect a board**.
2. Click **Create registration token** and copy the token right away, because it is shown once.

Registration tokens start with `soto_reg_`. Paste this value into `secrets.h` now and into the `SIMPLEOTA_REGISTRATION_TOKEN` secret later, because a tagged build rewrites `secrets.h` from the GitHub secrets.

You do not enter a device ID, because the board reports it when it registers. This sketch does not set its own, so SimpleOTAClient 1.3.0 sends the board's Wi-Fi station MAC, in lowercase with colons like `aa:bb:cc:dd:ee:ff`. The sketch also reports its framework and chip family, and leaves board and partition out, which is fine for OTA matching because the CI manifest leaves them out too.

Anyone who can read the board's flash can read the registration token. If it leaks, revoke it on the project page and create a new one. Boards that already registered keep working.

### API token

The GitHub workflow uploads firmware with a project API token, which is a different credential from the registration token.

1. Open the project.
2. On the **Project API tokens** card, click **Issue API token**.
3. Give it a name you will recognize later, such as `ci-upload`.
4. Copy the token right away, because it is shown once.

Project tokens start with `soto_proj_`. This value is the `SIMPLEOTA_API_TOKEN` secret, and it stays in GitHub. Never put it in the sketch, because it can upload firmware and manage deployments.

## Choose the chip

`scripts/build.sh` accepts one of these values for `SIMPLEOTA_CHIP`, and when the variable is unset or empty it builds `esp32`.

| Value | Board in the Arduino IDE | USB CDC On Boot |
| --- | --- | --- |
| `esp32` | ESP32 Dev Module | This board has no such menu |
| `esp32s2` | ESP32S2 Dev Module | Enabled |
| `esp32s3` | ESP32S3 Dev Module | Enabled |
| `esp32c3` | ESP32C3 Dev Module | Enabled |
| `esp32c6` | ESP32C6 Dev Module | Enabled |

The boards are under **Tools > Board > ESP32 Arduino**. Pick the Dev Module row that matches the chip you will put in `SIMPLEOTA_CHIP`, because the build script compiles `esp32:esp32:<chip>`, which is that Dev Module, and a different board entry, even for the same chip, can compile a different binary than GitHub will ship.

Every chip in the table uses the same partition scheme: **Tools > Partition Scheme > Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)**. If **Tools > Flash Size** is available, set it to **4MB (32Mb)**.

Open the serial monitor at 115200 baud, which is the speed of `Serial.begin` in the sketch. On the S2, S3, C3, and C6, set **Tools > USB CDC On Boot** to **Enabled**, which matches the `CDCOnBoot=cdc` the build script passes for those chips, so serial output from the sketch uses the native USB port. If the board has two USB sockets, open the serial monitor on the native USB one. The original ESP32 Dev Module has no USB CDC On Boot menu, so there is nothing to set there.

The library reports the chip family of the board you compile for, and GitHub sends that same family when it uploads, so if the IDE board and `SIMPLEOTA_CHIP` disagree, the device will not be offered the CI build.

## Add your local secrets

The sketch reads Wi-Fi and the registration token from a header that git does not track.

1. From the repository root, copy the example:

```bash
cp simpleOTA-starter-arduino/secrets.example.h simpleOTA-starter-arduino/secrets.h
```

2. Open `simpleOTA-starter-arduino/secrets.h` and replace the three placeholders:

| Field | Replace the placeholder with |
| --- | --- |
| `WIFI_SSID` | The Wi-Fi network name. The example value is `your-ssid`. |
| `WIFI_PASS` | The Wi-Fi password. The example value is `your-password`. |
| `SOTA_TOKEN` | The registration token from the project page (`soto_reg_...`). The example value is `your-registration-token`. |

`.gitignore` lists `secrets.h` and `build/`, so git does not commit either. Leave the example header as it is and edit only `secrets.h`.

Use the real network name, password, and token before you flash, and store the same three strings in GitHub before you tag.

## Flash over USB the first time

The first USB flash writes the bootloader, the partition table, and the application, while an over-the-air update replaces only the application, in the other app slot (`app0` and `app1` in the default table), and cannot change the partition table. That means the scheme you pick now stays on the board until you flash over USB again, and the default 4 MB scheme is the one with the two app slots SimpleOTA needs to install an update and roll back.

For a local IDE build, install SimpleOTAClient 1.3.0 yourself, and the CLI path below installs that same version for you.

### Arduino IDE

1. Install the ESP32 boards. In **File > Preferences**, add this Additional boards manager URL:

```text
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

2. Open **Tools > Board > Boards Manager**, search for `esp32`, and install **esp32 by Espressif Systems** version **3.3.12**, which is the core the GitHub workflow installs.
3. Open **Sketch > Include Library > Manage Libraries**, search for `SimpleOTAClient`, and install version **1.3.0**.
4. Open `simpleOTA-starter-arduino/simpleOTA-starter-arduino.ino`.
5. Under **Tools**, select the Dev Module from the table above, the partition scheme **Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)**, and Flash Size **4MB (32Mb)** when that menu exists. Set **USB CDC On Boot** as described in Choose the chip.
6. Under **Tools > Port**, select the board. If the board has two USB sockets, use the native USB port described in Choose the chip.
7. Click Upload.
8. Open **Tools > Serial Monitor** at 115200 baud, as described in Choose the chip.

### Arduino CLI

From the repository root, with `secrets.h` already filled in:

```bash
# Omit this line to build the default, esp32.
# Use esp32s2, esp32s3, esp32c3, or esp32c6 to match your board.
export SIMPLEOTA_CHIP=esp32

./scripts/build.sh
arduino-cli board list
```

`scripts/build.sh` installs ESP32 core 3.3.12 and SimpleOTAClient 1.3.0, then compiles into `build/`. Upload that build with the same fully qualified board name the script used, which for `esp32` is:

```bash
arduino-cli upload -p /dev/ttyUSB0 --input-dir build \
  --fqbn "esp32:esp32:esp32:PartitionScheme=default" \
  simpleOTA-starter-arduino
```

For any other supported chip, add `CDCOnBoot=cdc` and change the chip name, as in this S3 line:

```bash
arduino-cli upload -p /dev/ttyUSB0 --input-dir build \
  --fqbn "esp32:esp32:esp32s3:PartitionScheme=default,CDCOnBoot=cdc" \
  simpleOTA-starter-arduino
```

Replace `/dev/ttyUSB0` with the port from `arduino-cli board list`, which is a `COM` port on Windows, and if the board has two USB sockets, use the native USB port described in Choose the chip. Then open the monitor at 115200 baud:

```bash
arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200
```

If you opened the monitor after the board had already booted, press the reset button to print the startup lines again.

### A healthy serial log

With the library debug log left off, a healthy boot from the sketch looks like this:

```text
1.0.0
[app] Wi-Fi connecting....
[app] Wi-Fi connected: 192.168.1.50
```

`1.0.0` is the `FIRMWARE_VERSION` string. The dots after `Wi-Fi connecting` keep printing twice a second until the board joins the network, and the address on the last line is whatever DHCP gave the board, which `setup()` prints when it connects Wi-Fi. The first update check runs on the first `loop()` pass, right after `setup()` returns, and it registers the board. The connect page in the dashboard then shows the device ID and asks you for a name.

A new board registers by itself. A board that the project already has, but whose stored token is gone, for example because you erased its flash, logs `not registered (approval_required)` and waits for you. See Troubleshooting for how to let it back in.

## GitHub secrets and variables

Pull requests and pushes to `main` only compile, and those runs do not read your tokens. If `secrets.h` is missing, `scripts/build.sh` copies the example header and compiles that, and the run stays green.

A tag `v*` is the run that can upload. It writes `secrets.h` from repository secrets, compiles, and uploads only when both the API token and the project ID are present. Because tag builds take their Wi-Fi settings from the GitHub secrets `SIMPLEOTA_WIFI_SSID` and `SIMPLEOTA_WIFI_PASSWORD`, those must match the network the board uses, or the OTA image will not reconnect.

Add the values on the repository, not in an environment, under **Settings**, then **Secrets and variables**, then **Actions**, where the **Secrets** tab has **New repository secret** and the **Variables** tab has **New repository variable**.

`SIMPLEOTA_PROJECT_ID` and `SIMPLEOTA_CHIP` go on the **Variables** tab, because the workflow reads them with `vars`, and a value saved on the **Secrets** tab is invisible to that lookup, so the workflow receives an empty string.

| Name | Kind | Required | What it does | Where you get it | Example |
| --- | --- | --- | --- | --- | --- |
| `SIMPLEOTA_WIFI_SSID` | Secret | Required on a version tag. The tag build fails if it is missing, still a placeholder, or contains a newline. | Written into `secrets.h` as `WIFI_SSID`. | Your Wi-Fi network name. | `lab-wifi` |
| `SIMPLEOTA_WIFI_PASSWORD` | Secret | Required on a version tag. The tag build fails if it is missing, still a placeholder, or contains a newline. | Written into `secrets.h` as `WIFI_PASS`. | Your Wi-Fi password. | `correct-horse` |
| `SIMPLEOTA_REGISTRATION_TOKEN` | Secret | Required on a version tag. The tag build fails if it is missing, still a placeholder, contains a newline, or does not start with `soto_reg_`. | Written into `secrets.h` as `SOTA_TOKEN`. | **Connect a board**, **Create registration token**. | `soto_reg_...` |
| `SIMPLEOTA_API_TOKEN` | Secret | Required only if this tag should upload. If it is empty the build stays green and the upload is skipped. | Authorizes the release action to upload the binary and start the rollout. | **Project API tokens**, **Issue API token**. | `soto_proj_...` |
| `SIMPLEOTA_PROJECT_ID` | Variable | Required only if this tag should upload. If it is empty while the API token is set, the build stays green and the upload is skipped. | Tells the release action which project to upload to. | **Project ID** under the project name. | `123e4567-e89b-12d3-a456-426614174000` |
| `SIMPLEOTA_CHIP` | Variable | Optional. Empty means `esp32`. An unsupported value fails the build. | Selects the chip for the CI compile, and the chip family sent with the upload. | One of `esp32`, `esp32s2`, `esp32s3`, `esp32c3`, `esp32c6`. | `esp32s3` |

Troubleshooting quotes the message for each failed check or skipped upload and explains how to start that tag again.

## Cut a release

The sketch ships as version `1.0.0`. When you want devices to move to a new build, bump `FIRMWARE_VERSION` in `simpleOTA-starter-arduino/simpleOTA-starter-arduino.ino`, leaving the line in this form, with the version in quotes and nothing after it on the line:

```cpp
#define FIRMWARE_VERSION "1.0.1"
```

Commit that change, tag `v` plus the same version string, and push both the commit and the tag:

```bash
git add simpleOTA-starter-arduino/simpleOTA-starter-arduino.ino
git commit -m "Bump firmware to 1.0.1"
git tag v1.0.1
git push origin HEAD
git push origin v1.0.1
```

The tag has to match the string in the sketch exactly, so `v1.0.1` matches `1.0.1`, and a mismatch fails the build before compile with a message like:

```text
Tag v1.0.1 does not match FIRMWARE_VERSION 1.0.0.
```

Watch the run under the **Actions** tab on GitHub by opening the **Firmware** workflow and then the run for the tag you pushed, where the job is named **Build**. When the API token and the project ID are both set, the job summary heading is `SimpleOTA release`, and the table under it lists Build, Version, Security (`basic` when unsigned), and Channel (`stable` at 100%).

The workflow uploads `build/simpleOTA-starter-arduino.ino.bin`, the application binary, so you never upload a file yourself.

## The over-the-air update

Open the project in SimpleOTA and switch the toggle at the top right to **Advanced**, because Simple mode hides the artifact and deployment lists.

- The **Firmware artifacts** card, and the page behind it, list the build with the build number SimpleOTA assigned and the version label from the sketch (`1.0.1` in the example above). The version label is for you, and update order follows the build number.
- The **Deployments** card, and the page behind it, list the rollout, which this workflow starts on the `stable` channel at 100%, so the state is `active`. The progress cards count check-ins, and **Confirmed** counts the ones that confirmed the new build.

The first update check runs on the first `loop()` pass, right after `setup()` connects Wi-Fi, and later passes wait 3600 seconds, so about an hour, matching the default `check_interval_s` in SimpleOTAClient 1.3.0. Press reset after the release finishes to check right away instead of waiting.

On the serial monitor, a successful update is quiet and then familiar. The library downloads the binary, checks its SHA-256, writes the spare app slot, and reboots. This sketch leaves the `simpleota` log at its default, so those stages do not print their own lines. Warnings and errors still print. After the reboot you see the new version and the Wi-Fi lines again:

```text
1.0.1
[app] Wi-Fi connecting....
[app] Wi-Fi connected: 192.168.1.50
```

The new image is now on trial. `loop()` checks in first, and only a successful check-in leads to `simpleota_confirm()`, which prints nothing but marks the running image as good. An image that cannot reach SimpleOTA is therefore never kept. If a check-in fails during the trial, the sketch tries again after 10 seconds instead of an hour. The check that follows 10 seconds after the confirm reports `confirmed` to SimpleOTA. On the deployment page, open a checked-in device row and use **Timeline** to see the stages the device reported.

If the download or the SHA-256 check fails, the sketch prints this line and keeps running the firmware that was already on the board:

```text
[app] OTA failed, continuing
```

After a successful flash the new image still has to confirm, and this sketch confirms after its first successful check-in. If a new image never confirms within the library's window (300 seconds from `simpleota_init()`), the board automatically rolls back by rebooting into the previous firmware, and the serial monitor prints the old version string again, for example `1.0.0`, followed by the Wi-Fi lines. SimpleOTA records a `rolled_back` event, and by default the deployment pauses on the first one, so later devices are not offered that build while you look at it.

## Rollback and canary rollouts

### Rollback

Every update runs as a trial in the spare app slot, and the previous firmware stays in the other slot until the new image confirms. If the new image crashes, resets, or loses power before `simpleota_confirm()` runs, the bootloader starts the previous firmware on the next boot. If it keeps running but does not confirm within 300 seconds, the library rolls back as described above. Either way SimpleOTA records a `rolled_back` event with the reason.

Devices refuse a build that is not newer than the one they run. To put older code back on your devices, commit that code with a higher `FIRMWARE_VERSION` and tag it as in Cut a release. SimpleOTA gives it a new, higher build number, and devices install it like any other update.

### Canary rollouts

This workflow offers every release to all devices on the `stable` channel at once. To try a release on part of your devices first, add `rollout-percentage` to the `with:` block of the **Upload and start rollout** step in `.github/workflows/firmware.yml`:

```yaml
          rollout-percentage: '10'
```

The deployment then offers the build to about 10% of the devices on `stable`, and the same devices stay in that group. Watch **Confirmed** and any `rolled_back` events on the deployment page, then ramp the percentage up from that page. A ramp keeps the devices already included and cannot lower the percentage, so to stop a bad build, pause or cancel the deployment instead.

To ramp from CI, for example in a job that waits for an approval, see [Canary, then ramp](https://github.com/wassie-dev/simpleOTA-actions/blob/v1.1.1/README.md#canary-then-ramp) in simpleOTA-actions.

## Moving boards from a device or project token

If your copy of this starter still compiles in a `soto_dev_` or `soto_proj_` token, follow [Moving to registration tokens](https://wiki.simpleota.com/guides/moving-to-registration-tokens/). Take the sketch, scripts, and workflow from this version together, add the `SIMPLEOTA_REGISTRATION_TOKEN` secret, and release to one board or a small percentage first.

A board the project already has must wait for **Allow registration**, and it cannot check in or confirm until then. If you do not allow it early enough in the 300 second window, it rolls back to the old firmware, which keeps working with its old token, and by default the deployment pauses. The permission stays open, so click **Allow registration** and then resume the deployment. Each device gets one retry.

## Troubleshooting

These are the messages the scripts and the workflow actually print.

**`Missing secret SIMPLEOTA_WIFI_SSID.`** The **Write release secrets** step prints this when that secret is empty, and the same line is printed for `SIMPLEOTA_WIFI_PASSWORD` and `SIMPLEOTA_REGISTRATION_TOKEN`. Add the secret on the Secrets tab. A tag that has already been pushed does not start Actions again, so delete that tag locally and on the remote, then push the same tag, or push a new tag:

```bash
git tag -d v1.0.1
git push origin --delete v1.0.1
git tag v1.0.1
git push origin v1.0.1
```

A new tag has to match `FIRMWARE_VERSION`, and the Cut a release section shows how to bump the sketch and push that tag.

**`Secret SIMPLEOTA_REGISTRATION_TOKEN is still a placeholder.`** The same line is printed for the Wi-Fi secrets. Replace the placeholder with the real value, then delete and push the tag with the commands above.

**`Secret SIMPLEOTA_WIFI_PASSWORD contains a newline.`** The same line is printed for the other two secrets. Enter the secret as a single line, then delete and push the tag with the commands above.

**`secrets.h uses a placeholder value.`** A release compile found a placeholder from `secrets.example.h` still in `secrets.h`. Locally, replace it as described in Add your local secrets, and on GitHub, where that file is written from the repository secrets, correct those and push the tag again with the commands above.

**`SOTA_TOKEN is not a registration token (soto_reg_...).`** A release build accepts only a registration token, never a device token (`soto_dev_`) or a project token (`soto_proj_`). Put the `soto_reg_...` value in `SIMPLEOTA_REGISTRATION_TOKEN`, or in `secrets.h` for a local release compile, then delete and push the tag with the commands above.

**`Release build is missing secrets.h.`** A release compile ran without that header. Copy `secrets.example.h` to `secrets.h`, as described in Add your local secrets, or export the three `SIMPLEOTA_*` values and run `./scripts/secrets.sh write`. On GitHub the write step creates the file.

**`FIRMWARE_VERSION was not found in the sketch.`** The version line is missing, or it is no longer a single line of the form `#define FIRMWARE_VERSION "1.0.1"`.

**`Tag v1.0.1 does not match FIRMWARE_VERSION 1.0.0.`** The tag and the sketch disagree, and usually you meant the new version. Set `FIRMWARE_VERSION` to match the tag, commit, and push that commit, then delete the old tag locally and on the remote and tag the new commit again:

```bash
git add simpleOTA-starter-arduino/simpleOTA-starter-arduino.ino
git commit -m "Bump firmware to 1.0.1"
git push origin HEAD
git tag -d v1.0.1
git push origin --delete v1.0.1
git tag v1.0.1
git push origin v1.0.1
```

If you tagged too high by mistake, delete that tag locally and on the remote, then push a tag that matches the version already in the sketch.

**`Unsupported SIMPLEOTA_CHIP 'esp32s4'. Supported chips: esp32, esp32s2, esp32s3, esp32c3, esp32c6.`** Set `SIMPLEOTA_CHIP` to one of the values in the table above. An empty variable means `esp32`.

**The Build job is green, and the summary says the upload was skipped.** The summary is one of these two, matching the table rows for `SIMPLEOTA_API_TOKEN` and `SIMPLEOTA_PROJECT_ID`:

- `The SIMPLEOTA_API_TOKEN secret is not set. This tag built the firmware and did not upload it or start a rollout.`
- `SIMPLEOTA_API_TOKEN is set, but the SIMPLEOTA_PROJECT_ID repository variable is empty. The release action requires both, so nothing was uploaded.` A project ID saved as a secret produces this result.

Add the missing value. A tag that has already been pushed does not start Actions again, so delete it locally and on the remote and push the same tag with the commands in the missing-secret note above, or push a new tag.

A successful tag run shows the job summary heading `SimpleOTA release`, with a table listing Build, Version, Security (`basic` when unsigned), and Channel (`stable` at 100%).

**`[app] OTA failed, continuing`** The board reached `simpleota_apply()` and it did not succeed, so the current firmware keeps running. The usual causes are a download that stopped or a SHA-256 mismatch, and the deployment timeline for that device has the reason the library reported.

**`[app] SimpleOTA did not start; see the log above`** `simpleota_init()` did not return `ESP_OK`. The log line above it names the cause, such as a token that is missing or contains a control character.

**`registration failed (HTTP 401)`** SimpleOTA does not know the registration token in `SOTA_TOKEN`, or it was revoked. Create a new one, put it in `secrets.h` and in the `SIMPLEOTA_REGISTRATION_TOKEN` secret, and flash over USB again. Any other number says nothing about the token: `-1` usually means no response, and `408`, `429`, or `5xx` means the server is busy.

**`not registered (approval_required)`** The registration token works, but the project already has a device with this ID and the board could not show its token. If you erased or reflashed this board yourself, or checked on the board that it runs your build, click **Allow registration** on the device page. Otherwise leave the request, because it may come from another board that uses the same ID. Outside a trial the sketch asks again after an hour, so press reset to ask right away.

**`not registered (registration_closed)` or `not registered (over_limit)`** The board is new, and **Accept new boards** is off or your plan has no room for another device. Fix that in the dashboard, then press reset.

**`server rejected the token (HTTP 401)`** The library logs this on the `simpleota` tag, and the same warning is printed for HTTP 403 with that status in the line. If `registration failed` follows it, see that entry above. Otherwise SimpleOTA refused a check-in: the board's stored device token was revoked, or `SOTA_TOKEN` is not a registration token, or the installed SimpleOTAClient is older than 1.3.0 and cannot register. For a revoked token, click **Allow registration** on the device page.

**The serial monitor stays blank.** Set the baud rate, USB CDC On Boot, and the USB port as described in Choose the chip, then press reset after you open the monitor.

**Wi-Fi never gets past the dots.** `WIFI_SSID` or `WIFI_PASS` does not match the network, and the board will not check in until it connects. A USB flash uses `secrets.h` and a tag build uses `SIMPLEOTA_WIFI_SSID` and `SIMPLEOTA_WIFI_PASSWORD`, so fix `secrets.h`, flash over USB again, and update those GitHub secrets before the next tag.

## Help

See the [SimpleOTA documentation](https://wiki.simpleota.com/).

Other parts of SimpleOTA:

- [simpleOTA-starter-esp-idf](https://github.com/wassie-dev/simpleOTA-starter-esp-idf) is the same kind of template for an ESP-IDF project.
- [simpleOTA-cli](https://github.com/wassie-dev/simpleOTA-cli) signs, uploads, and rolls out firmware from your own machine.
- To use SimpleOTAClient from PlatformIO, follow the [installation steps](https://github.com/wassie-dev/simpleOTAClient-Arduino/blob/v1.3.0/README.md#installation) in its README.

## License

MIT. See [LICENSE](LICENSE).
