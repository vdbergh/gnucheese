# GnuCheese

GnuCheese is an independent fork of the venerable GNU Chess 5.07 chess
engine.

GnuCheese is unrelated to GNU Chess 6 which has been released by the
Free Software Foundation and which is a rebranded Fruit engine.

Currently GnuCheese is about 180 elo stronger than GNU Chess 6 at the
time control of 40 moves per 60 seconds.

## History

This project was originally started as an attempt to fix a number of
well-known bugs in GNU Chess 5.07 which dragged down its intrinsic
strength. A number of updated versions were released, the most recent
one being GNU Chess 5.60. To reduce the possibility of confusion with
GNU Chess 6, the engine has now been renamed as GnuCheese 1.00.

## Features

- GnuCheese supports both the UCI and the CECP (xboard) protocol for
  seamless integration with every possible Chess GUI.
- GnuCheese supports Gaviota endgame table bases, allowing for more
  accurate endgame play.
- GnuCheese compiles seamlessly on Windows, Linux and Android.

## Building

```sh
make
make install
```

See [INSTALL](INSTALL) for more information.
