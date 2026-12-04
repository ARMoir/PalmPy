# From ARMoir/PY86 ports/dos16/tests/pythonclock, original face and hands.
def setface():
    clockstring = ""
    clockstring = clockstring + "   ~-------------~    " + chr(10) 
    clockstring = clockstring + " ('..'11..12..1'..')  " + chr(10)
    clockstring = clockstring + "| :               : | " + chr(10);
    clockstring = clockstring + "| :10            2: | " + chr(10);
    clockstring = clockstring + "| :               : | " + chr(10);
    clockstring = clockstring + "| :               : | " + chr(10);
    clockstring = clockstring + "| :9      @      3: | " + chr(10);
    clockstring = clockstring + "| :               : | " + chr(10);
    clockstring = clockstring + "| :               : | " + chr(10);
    clockstring = clockstring + "| :8             4: | " + chr(10);
    clockstring = clockstring + "| :               : | " + chr(10);
    clockstring = clockstring + " ('..'7...6...5'..')  " + chr(10);
    clockstring = clockstring + "   ~-------------~    " + chr(10);
    return clockstring

def sethour(hours, clockchar):

    if (hours > 12):
        hours -= 12
    elif (hours == 0):
        hours = 12

    if (hours == 1):
        clockchar[82] = "H" 
        clockchar[104] = "/" 
        
    if (hours == 2):
        clockchar[107] = "H" 
        clockchar[128] = "/" 
        
    if (hours == 3):
        clockchar[153] = "H" 
        clockchar[152] = "-" 
        clockchar[151] = "-"     
        
    if (hours == 4):
        clockchar[199] = "H" 
        clockchar[174] = "\\" 

    if (hours == 5):
        clockchar[220] = "H" 
        clockchar[196] = "\\" 
        
    if (hours == 6):
        clockchar[217] = "H" 
        clockchar[194] = "|" 
        
    if (hours == 7):
        clockchar[214] = "H" 
        clockchar[192] = "/" 
        
    if (hours == 8):
        clockchar[189] = "H" 
        clockchar[168] = "/" 
        
    if (hours == 9):
        clockchar[143] = "H" 
        clockchar[144] = "-" 
        clockchar[145] = "-" 
        
    if (hours == 10):
        clockchar[97] = "H" 
        clockchar[122] = "\\" 
        
    if (hours == 11):
        clockchar[76] = "H" 
        clockchar[100] = "\\" 
        
    if (hours == 12):
        clockchar[79] = "H" 
        clockchar[102] = "|" 

    return clockchar

def setminute(minutes, clockchar):

    if(minutes >= 55):
        clockchar[52] = "M"
        clockchar[76] = "\\"
        clockchar[100] = "\\"

    elif(minutes >= 50):
        clockchar[73] = "M" 
        clockchar[97] = "\\"
        clockchar[122] = "\\"

    elif(minutes >= 45):
        clockchar[142] = "M"
        clockchar[143] = "-"
        clockchar[144] = "-" 
        clockchar[145] = "-"

    elif(minutes >= 40):
        clockchar[211] = "M"
        clockchar[189] = "/"
        clockchar[168] = "/"

    elif(minutes >= 35):
         clockchar[236] = "M"
         clockchar[214] = "/" 
         clockchar[192] = "/" 

    elif(minutes >= 30):
        clockchar[240] = "M"
        clockchar[217] = "|";
        clockchar[194] = "|" 

    elif(minutes >= 25):
        clockchar[244] = "M" 
        clockchar[220] = "\\" 
        clockchar[196] = "\\"

    elif(minutes >= 20):
        clockchar[223] = "M"
        clockchar[199] = "\\"
        clockchar[174] = "\\"

    elif(minutes >= 15):
        clockchar[154] = "M"
        clockchar[153] = "-"
        clockchar[152] = "-"
        clockchar[151] = "-"

    elif(minutes >= 10):
        clockchar[85] = "M"
        clockchar[107] = "/"
        clockchar[128] = "/"

    elif(minutes >= 5):
        clockchar[60] = "M"
        clockchar[82] = "/"
        clockchar[104] = "/"

    elif(minutes >= 0):
        clockchar[56] = "M"
        clockchar[79] = "|"
        clockchar[102] = "|" 

    return clockchar

def setsecond(seconds, minute, clockchar):
     if (seconds % 2 == 0):

        if (minute == 0):
            clockchar[148] = "*"

        elif (minute ==1):  
            clockchar[37] = "*" 
        
        elif (minute ==2):
            clockchar[86] = "*" 
        
        elif (minute ==3):       
            clockchar[155] = "*"       

        elif (minute ==4):       
            clockchar[224] = "*"       

        elif (minute ==5):       
            clockchar[267] = "*"
        
        elif (minute ==6):       
            clockchar[263] = "*"
        
        elif (minute ==7):       
            clockchar[259] = "*"
        
        elif (minute ==8):       
            clockchar[210] = "*" 
        
        elif (minute ==9):   
            clockchar[141] = "*"
     
     return clockchar

def _render(h, m, s):
    chars = list(setface())
    sethour(h, chars)
    setminute(m, chars)
    setsecond(s, m % 10, chars)
    return ''.join(chars)


def frame(h, m, s):
    print(_render(h, m, s), end='')


def main(window):
    import time

    window.keypad(False)
    window.timeout(250)
    previous = None
    while True:
        now = time.localtime()
        rows, columns = window.getmaxyx()
        view = (now[3], now[4], now[5], rows, columns)
        if view != previous:
            window.erase()
            if rows >= 14 and columns >= 22:
                lines = _render(now[3], now[4], now[5]).split('\n')
                for y in range(len(lines)):
                    if lines[y]:
                        window.addstr(y, 0, lines[y])
                window.addstr(13, 0, 'Q quits')
            elif rows > 1 and columns >= 10:
                window.addstr(0, 0, 'Need 22x14')
            window.refresh()
            previous = view
        if window.getch() in (ord('q'), ord('Q'), 27):
            return


def run():
    import curses

    curses.wrapper(main)


if __name__ == '__main__':
    run()
