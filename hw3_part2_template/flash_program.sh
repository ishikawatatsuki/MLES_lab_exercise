#!/bin/bash

picotool load build_digit_recognition/digit_recognition.uf2
picotool load build_letter_recognition/letter_recognition.bin --offset 0x10140000