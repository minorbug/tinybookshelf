# tinybookshelf

My son has an Acer Aspire One D250 — a 2009 netbook with a single-core Atom processor, 1GB of RAM, and a 1024x600 screen. It runs Debian 12. We use [audiobookshelf](https://www.audiobookshelf.org/) at home to manage our audiobook and podcast library, but the official mobile app is a NuxtJS/Capacitor hybrid that expects a modern phone. No chance of running it on the Aspire One.

So I built tinybookshelf: a bare-bones Qt5 Widgets client that does the three things we actually need — browse the library, play audio, and sync progress across devices.

![tinybookshelf screenshot](screenshot.png)

It connects to an audiobookshelf server, pulls down library items with cover art, and streams audio with chapter navigation. Search filters episodes locally as you type. Playback position syncs to the server every 60 seconds, so my son can pause on the netbook and pick up on another device.

The whole thing compiles to a 544KB binary. It uses about 20MB of RAM at idle. Cold start is under two seconds on the Atom.

What it doesn't do: offline downloads, speed adjustment, e-reader mode, or anything else that didn't fit the use case. The audiobookshelf server handles transcoding when needed.

Built with C++17, Qt5 Widgets, QMediaPlayer (GStreamer backend on Linux), and CMake. Icons from [Heroicons](https://heroicons.com). Licensed GPLv3, same as the audiobookshelf project it talks to.

Source: [github.com/mattbaker/tinybookshelf](https://github.com/mattbaker/tinybookshelf)
