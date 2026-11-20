import processing.serial.*;
import be.tarsos.dsp.*;
import be.tarsos.dsp.io.jvm.AudioDispatcherFactory;
import be.tarsos.dsp.pitch.*;

Serial port;
AudioDispatcher dispatcher;

String cNote = "Listening..."; //display the note on screen
char note = '0'; //send note to arduino
final String serialName = "COM3"; //Change it to match your port name
final int BAUD_RATE = 9600;

String[] Mnotes = 
{
    "Do (C)", "Do# (C#)", "Re (D)", "Re# (D#)", 
    "Mi (E)", "Fa (F)", "Fa# (F#)", "Sol (G)", 
    "Sol# (G#)", "La (A)", "La# (A#)", "Ti (B)"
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
    if (hz > 0) {
        //calculating the frequency or the note
        int midNote = round(69 + 12 * (log(hz / 440.0) / log(2)));
        //finding the note ignore low and high of the same note -> low C == high C == C
        int ntIdx = midNote % 12;
        if (ntIdx < 0) ntIdx += 12;
        cNote = Mnotes[ntIdx] + "\n" + nf(hz, 0, 1) + " Hz";
        switch (ntIdx) {
            case 0:
                note = '1'; //Do / C
                break;
            case 2:
                note = '2'; //Re / D
                break;
            case 4:
                note = '3'; //Mi / E
                break;
            case 5:
                note = '4'; //Fa / F
                break;
            case 7: 
                note = '5'; //Sol / G
                break;
            case 9:
                note = '6'; //La / A
                break;
            case 11:
                note = '7'; //Ti / B
                break;
            default:
                note = '0';
                break;
        }
    } else {
        cNote = "Listening...";
        note = '0';
    }
    port.write(note);
}

void draw() {
    background(30);
    fill(255,255,255);
    text(cNote, width/2, height/2);
}