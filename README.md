# Mayu Motion Core

ゲームフォルダの形式推定、ファイルの取り込み、セーブ先の管理、吉里吉里の仮想パスと起動スクリプトの検査に使うソースです。単独でゲームを実行するアプリではありません。

## テスト

C11、C++17、zlib、POSIX シェルを使います。Swift の取り込み画面は iOS 用です。

```sh
sh tests/test_game_format.sh
sh tests/test_boot_paths.sh
sh tests/test_authorized_startup.sh
```

形式推定には直下の通常ファイル名だけを渡してください。認証、完全性、起動可否は判定しません。起動試験は合成データだけを使用します。

## ライセンス

Mozilla Public License 2.0。条件は LICENSE を参照してください。ゲーム、フォント、第三者製エンジンのバイナリは含みません。
