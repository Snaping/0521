class AudioManager {
    constructor() {
        this.audioContext = null;
        this.enabled = true;
        this.initialized = false;
    }

    init() {
        if (this.initialized) return;
        try {
            this.audioContext = new (window.AudioContext || window.webkitAudioContext)();
            this.initialized = true;
        } catch (e) {
            console.warn('Web Audio API not supported');
        }
    }

    setEnabled(enabled) {
        this.enabled = enabled;
    }

    playTone(frequency, duration, volume = 0.1) {
        if (!this.enabled || !this.initialized || !this.audioContext) return;

        const oscillator = this.audioContext.createOscillator();
        const gainNode = this.audioContext.createGain();

        oscillator.connect(gainNode);
        gainNode.connect(this.audioContext.destination);

        oscillator.frequency.value = frequency;
        oscillator.type = 'sine';

        const now = this.audioContext.currentTime;
        gainNode.gain.setValueAtTime(0, now);
        gainNode.gain.linearRampToValueAtTime(volume, now + 0.01);
        gainNode.gain.exponentialRampToValueAtTime(0.001, now + duration);

        oscillator.start(now);
        oscillator.stop(now + duration);
    }

    playClick() {
        const notes = [523.25, 659.25, 783.99, 1046.50];
        const note = notes[Math.floor(Math.random() * notes.length)];
        this.playTone(note, 0.05, 0.03);
    }

    playAnchorSound(anchorIndex) {
        const baseFreq = 200;
        const frequency = baseFreq + (anchorIndex * 60);
        this.playTone(frequency, 0.08, 0.02);
    }

    playStart() {
        this.playTone(523.25, 0.1, 0.1);
        setTimeout(() => this.playTone(659.25, 0.1, 0.1), 100);
        setTimeout(() => this.playTone(783.99, 0.15, 0.1), 200);
    }

    playPause() {
        this.playTone(783.99, 0.1, 0.08);
        setTimeout(() => this.playTone(523.25, 0.15, 0.08), 100);
    }

    playReset() {
        this.playTone(400, 0.08, 0.08);
        setTimeout(() => this.playTone(300, 0.08, 0.08), 80);
        setTimeout(() => this.playTone(200, 0.15, 0.08), 160);
    }
}

window.AudioManager = AudioManager;
