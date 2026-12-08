import processing.serial.*;
import be.tarsos.dsp.*;
import be.tarsos.dsp.io.jvm.AudioDispatcherFactory;
import be.tarsos.dsp.pitch.*;

Serial port;
AudioDispatcher dispatcher;
final int PIN = 32;

String cNote = "Listening..."; //display the note on screen
char note = '0'; //send note to arduino
final String serialName = "COM3"; //Change it to match your port name
final int BAUD_RATE = 115200;
final float MID_C_HZ = 261.6255653;

String[] Mnotes = 
{
    "Col 0 (E3)", "Col 1", "Col 2 (F#3)", "Col 3",
    "Col 4 (G#3)", "Col 5", "Col 6 (A#3)", "Col 7",
    "Col 8 (C4)", "Col 9", "Col 10 (D4)", "Col 11",
    "Col 12 (E4)", "Col 13", "Col 14 (F#4)", "Col 15"
};

char[] noteCodes = 
{
    '0', '1', '2', '3', 
    '4', '5', '6', '7', 
    '8', '9', 'A', 'B',
    'C', 'D', 'E', 'F'
};

void setup() {
    size(256,200);
    textAlign(CENTER, CENTER);
    textSize(26);
    port = new Serial(this, serialName, BAUD_RATE);

    //java force laptop microphone to use try catch
    try {
        int rate = 44100;
        int buf = 2048;
        int overlap = 0;
        dispatcher = AudioDispatcherFactory.fromDefaultMicrophone(rate, buf, overlap);
        
        PitchDetectionHandler pdh = new PitchDetectionHandler() {
            @Override
            public void handlePitch(PitchDetectionResult result, AudioEvent event) {
                float pitchInHz = result.getPitch();
                processPitch(pitchInHz);
            }
        };

       PitchProcessor p = new PitchProcessor(PitchProcessor.PitchEstimationAlgorithm.YIN, rate, buf, pdh);
       dispatcher.addAudioProcessor(p);
       new Thread(dispatcher, "Audio Dispatcher").start();

    } catch (Exception e) {
        e.printStackTrace();
    }
}

void processPitch(float hz) {
    //calculating the frequency or the note
    if (hz > 0) {
        //using standard C4 which is 80, 5 octaves up with 16 notes/octave
        int midNote = round(80 + 16 * (log(hz / MID_C_HZ) / log(2)));
        //map the index to the matrix 
        //constrain take care of oob error 
        //--> too low/too high will be limited to 0 or 15
        int ntIdx = constrain(midNote - 72, 0, 15);
        //what it display on screen
        cNote = Mnotes[ntIdx] + "\n" + nf(hz, 0, 1) + " Hz";
        //set the corresponding I
        note = noteCodes[ntIdx];
        //only sent data when notes are detected
        port.write(note);
    }
}

void draw() {
    background(30);
    fill(255,255,255);
    text(cNote, width/2, height/2);
}
