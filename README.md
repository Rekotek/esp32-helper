# ESP32 at hand

[Русская версия](README.ru.md)

A handbook for my students who move from Arduino to a more powerful board, the ESP32-S3 SuperMini: with Wi-Fi, Bluetooth and much more memory.

**[Open the handbook](https://esp32-helper.vercel.app)** (in Russian)

![A page of the handbook: an interactive pin map of the board with one pin selected](.github/images/pinout.png)

*The pin map. Green pins are free to use, yellow ones need care. The student clicks a pin and sees what it can do.*

## Why I made it

I teach electronics and Arduino programming to children. For the students who have outgrown the Arduino Uno, I am preparing a next stage with the ESP32. The board is small and cheap, but it is less forgiving: it works at 3.3 volts, and some pins are already taken or behave in a special way.

This handbook keeps everything for the course in one place: how to connect a part, which pin to choose, and what to do when something does not work.

## What the students will build

The course goes from a first light to projects made in pairs:

- a traffic light, a night lamp and games on an LED matrix
- a weather station with its own web page
- a "hot potato" game for four boards that talk by radio
- a robot arm that remembers its movements
- a car driven from a phone, which brakes in front of a wall
- a motion detector with a second board that has a camera

At the end of each part, the students will present their own project.

## What is inside

- **An interactive pin map** for three ESP32-S3 boards
- **More than 100 sketches** for the lessons and games; every one is compiled automatically when the code changes
- **How to connect the parts:** screen, sensors, servo, sound, camera, battery
- **Errors in plain language:** what you see, why it happens, what to do
- **A course map** with the topic and the result of each lesson

## More teaching tools

- [FPGA at hand](https://github.com/Rekotek/fpga-helper): the same kind of handbook for the FPGA course
- [Circuit editor](https://github.com/Rekotek/circuit-editor): large, clear circuit cards for children to read, print and draw
- [LED Matrix 8×8 Editor](https://github.com/Rekotek/led-matrix-editor): draw a picture, get the code for an Arduino LED matrix
- [FPGA SIM](https://github.com/Rekotek/fpga-sim): FPGA boards simulated in the browser

## For developers

The site is made with [VitePress](https://vitepress.dev).

```
npm install
npm run docs:dev
```

The structure of the project and the checks are described in [`README.ru.md`](README.ru.md) (in Russian).

## License

MIT, see [`LICENSE`](LICENSE).
