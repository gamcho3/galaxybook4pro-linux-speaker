# Galaxy Book4 Pro Linux Speaker Fix

삼성 갤럭시북4 프로(NP940XGK)를 리눅스에서 쓸 때 **내장 스피커에서 소리가 나지 않는 문제**를 고치는 DKMS 모듈 패키지입니다.
이어폰·HDMI·블루투스는 원래 잘 되고, 노트북 스피커만 무음인 경우에 해당합니다.

> English: DKMS package that enables the internal speakers (4× MAX98390 smart amps) on the Samsung Galaxy Book4 Pro (NP940XGK, HDA subsystem `144d:ca07`) on Linux, based on the unmerged upstream patch [thesofproject/linux PR #5616](https://github.com/thesofproject/linux/pull/5616).

## 테스트 환경

| 항목 | 값 |
|---|---|
| 기기 | Samsung Galaxy Book4 Pro 14" (NP940XGK) |
| 코덱 / 하위 장치 ID | Realtek ALC298 / `0x144dca07` |
| 앰프 | MAX98390 × 4 (I2C, ACPI `MAX98390:00`) |
| OS / 커널 | Ubuntu 26.04.1 LTS / `7.0.0-44-generic` |
| Secure Boot | 꺼짐 |

다른 커널 버전이나 배포판에서는 확인하지 않았습니다.

## 원인

스피커 앰프(MAX98390 4개)를 켜려면 다음이 필요한데, 현재 정식 커널에는 없습니다.

1. MAX98390용 HDA 사이드 코덱 드라이버
2. `serial-multi-instantiate`가 ACPI 장치 `MAX98390` 하나를 앰프 4개로 나눠 등록하는 기능
3. `snd_hda_codec_alc269`의 이 모델용 quirk (`ALC298_FIXUP_SAMSUNG_MAX98390_4_AMPS`)
4. `drivers/acpi/scan.c`에서 `MAX98390`을 일반 I2C 장치로 등록하지 않게 하는 설정

## 이 패키지가 하는 일

PR #5616을 **Ubuntu 7.0.0-44 커널 소스**에 맞춰 적용한 모듈을 DKMS로 설치합니다.

| 모듈 | 내용 |
|---|---|
| `snd-hda-codec-alc269` | Ubuntu 소스 + Galaxy Book4/5 MAX98390 quirk |
| `snd-hda-scodec-max98390`, `snd-hda-scodec-max98390-i2c` | 새 앰프 드라이버 (PR #5616) |
| `snd-soc-max98390` | `max98390_regmap` export 추가 |
| `serial-multi-instantiate` | `MAX98390` ID 추가 |
| `max98390-smi-shim` | **이 저장소에서 새로 작성.** 아래 참고 |

### `max98390-smi-shim`

4번(`drivers/acpi/scan.c`)은 커널 본체에 들어 있어 모듈로 바꿀 수 없습니다.
이 보조 모듈은 부팅 시 ACPI가 만든 단일 I2C 장치 `i2c-MAX98390:00`을 제거하고, 같은 ACPI 노드로 플랫폼 장치 `MAX98390:00`을 등록합니다.
그러면 패치된 `serial-multi-instantiate`가 업스트림 패치와 똑같이 앰프 4개(`i2c-MAX98390:00-max98390-hda.0`~`.3`)를 만들고, `alc269`가 이를 스피커 출력에 연결합니다.

## 설치

```bash
sudo apt install build-essential dkms
git clone https://github.com/gamcho3/galaxybook4pro-linux-speaker.git
cd galaxybook4pro-linux-speaker
sudo ./install.sh
```

설치 후 재부팅하세요.

## 확인

```bash
lsmod | grep max98390
journalctl -k -b | grep -iE "max98390|Instantiated"
```

정상이면 `Instantiated 4 I2C devices.`와 `MAX98390 HDA component bound (index 0~3)`가 보입니다.

## 제거

```bash
sudo ./uninstall.sh
```

재부팅하면 원래 커널 모듈로 돌아갑니다.

## 주의

- **비공식 패치입니다.** 사용에 따른 책임은 사용자에게 있습니다.
- Secure Boot가 켜져 있으면 DKMS 모듈 서명(MOK 등록)이 필요합니다.
- 서명되지 않은 외부 모듈이라 커널 로그에 `taints kernel` 메시지가 나오며, 작동에는 문제없습니다.
- 커널이 업데이트되면 DKMS가 자동으로 다시 빌드합니다. 새 커널과 소스가 맞지 않으면 빌드가 실패할 수 있습니다.
- 이 패키지는 `alc269`, `serial-multi-instantiate`, `snd-soc-max98390`을 Ubuntu 7.0.0-44 기준 소스로 **대체**합니다. 배포판 커널에 정식 지원이 들어오면 `uninstall.sh`로 제거하세요.
- 윈도우의 Dolby Atmos 등 음향 보정이 없어서 소리가 윈도우보다 가볍게 들릴 수 있습니다.

## 출처 및 라이선스

- 앰프 드라이버와 quirk: [thesofproject/linux PR #5616](https://github.com/thesofproject/linux/pull/5616) (원본 패치: `pr5616.patch`)
- 나머지 커널 소스: Linux 7.0 / Ubuntu `Ubuntu-7.0.0-44.44`
- 참고: [Andycodeman/samsung-galaxy-book-linux-fixes](https://github.com/Andycodeman/samsung-galaxy-book-linux-fixes)

리눅스 커널 코드에서 파생되었으므로 **GPL-2.0** 라이선스를 따릅니다. [LICENSE](LICENSE)를 참고하세요.
