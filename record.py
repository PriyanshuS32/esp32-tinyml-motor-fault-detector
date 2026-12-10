import serial, sys, time

port, label = sys.argv[1], sys.argv[2]
ser = serial.Serial(port, 115200)
fname = f"{label}.{int(time.time())}.csv"
with open(fname, "w") as f:
    f.write("timestamp,current_mA,voltage_V\n")
    print("Recording to", fname, "- press Ctrl+C to stop")
    try:
        while True:
            line = ser.readline().decode(errors="ignore").strip()
            try:
                t, mA, v = line.split(",")
                mA, v = float(mA), float(v)
            except ValueError:
                continue
            if mA < -100 or (mA <= 0.5 and v < 5.9):
                continue
            f.write(f"{t},{mA},{v}\n")
    except KeyboardInterrupt:
        pass