# zmk-feature-runtime-hold-tap

**ZMK の長押し（hold-tap：`&mt`・`&lt` など）の判定時間を、FW を書き換えずに変えられるようにするモジュールです。**

4mple Keeb Studio の「判定時間」の画面から変更・保存します。

---

## ✨ できること

hold-tap ごとに、次の値を変えられます。

| 値 | 内容 |
|---|---|
| `tapping-term-ms` | 長押しと判定するまでの時間 |
| `quick-tap-ms` | 続けて押したときに、タップとして扱う時間 |
| `require-prior-idle-ms` | 直前のキー入力から、この時間がたっていないとタップにする |
| `flavor` | 判定のしかた |
| `retro-tap` | 長押しのまま何も押さずに離したとき、タップを送る |
| `hold-while-undecided`（`-linger`） | 判定がつくまで、長押しの側を押しておく |
| `hold-trigger-on-release` | `hold-trigger-key-positions` による判定を、ほかのキーを離したときに行う |

- 長押しの処理は、ZMK 本体のもの（`app/src/behaviors/behavior_hold_tap.c`）を、ビルドのときに写して使います。動きも、キーの押下を受け取る順番も、ZMK の hold-tap と同じです。
- 値は hold-tap ごとに、settings の `rht/<デバイス名>`（例：`rht/mod_tap`）に保存されます。devicetree の値に戻すと消えます。
- `hold-trigger-key-positions` など、キー番号の並びは変えられません（devicetree の値のままです）。

> [!NOTE]
> cormoran 氏の ZMK フォーク（custom Studio protocol）が必要です。
> サブシステム名は `keeb__hold_tap` で、変更には Studio のロックの解除が必要です。

---

## 🚀 使い方

`config/west.yml` に追加し、キーマップで、対象の hold-tap の compatible を変えます。

```yaml
    - name: zmk-feature-runtime-hold-tap
      remote: 4mplelab   # url-base: https://github.com/4mplelab
      revision: main
```

```dts
&mt { compatible = "zmk,behavior-runtime-hold-tap"; };
&lt { compatible = "zmk,behavior-runtime-hold-tap"; };
```

`zmk,behavior-hold-tap` と同じプロパティ（`tapping-term-ms`・`flavor` など）が、そのまま使えます。

---

## ⚙️ 設定

| Kconfig | 既定 | 内容 |
|---|---|---|
| `CONFIG_ZMK_RUNTIME_HOLD_TAP_MAX_INSTANCES` | 8 | 対象にできる hold-tap の数（Studio に返せるのは 8 まで） |
| `CONFIG_ZMK_RUNTIME_HOLD_TAP_MAX_HELD` | 10 | 同時に押したままにできる数 |
| `CONFIG_ZMK_RUNTIME_HOLD_TAP_MAX_CAPTURED_EVENTS` | 40 | 判定中に貯めておくイベントの数 |
| `CONFIG_ZMK_RUNTIME_HOLD_TAP_STUDIO_RPC` | y（Studio があるとき） | Studio から変更できるようにする |

ZMK の `behavior_hold_tap.c` が変わって写せなくなった場合は、ビルドが止まって知らせます。
