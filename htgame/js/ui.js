class UIController {
    constructor() {
        this.canvas = document.getElementById('gameCanvas');
        this.audioManager = new AudioManager();
        this.game = new ChaosGame(this.canvas, this.audioManager);

        this.startBtn = document.getElementById('startBtn');
        this.pauseBtn = document.getElementById('pauseBtn');
        this.resetBtn = document.getElementById('resetBtn');
        this.speedRange = document.getElementById('speedRange');
        this.speedValue = document.getElementById('speedValue');
        this.colorSelect = document.getElementById('colorSelect');
        this.soundToggle = document.getElementById('soundToggle');
        this.pointCountEl = document.getElementById('pointCount');
        this.iterationEl = document.getElementById('iteration');

        this.statsUpdateInterval = null;

        this.bindEvents();
        this.updateStatsDisplay();
    }

    bindEvents() {
        this.startBtn.addEventListener('click', () => this.handleStart());
        this.pauseBtn.addEventListener('click', () => this.handlePause());
        this.resetBtn.addEventListener('click', () => this.handleReset());

        this.speedRange.addEventListener('input', (e) => {
            const speed = parseInt(e.target.value);
            this.speedValue.textContent = `${speed}x`;
            this.game.setSpeed(speed);
        });

        this.colorSelect.addEventListener('change', (e) => {
            this.game.setColorTheme(e.target.value);
        });

        this.soundToggle.addEventListener('change', (e) => {
            this.audioManager.setEnabled(e.target.checked);
        });

        this.canvas.addEventListener('click', () => {
            this.audioManager.init();
        });
    }

    handleStart() {
        this.audioManager.init();
        this.audioManager.playStart();
        this.game.start();
        this.startBtn.disabled = true;
        this.pauseBtn.disabled = false;
        this.startStatsUpdate();
    }

    handlePause() {
        if (this.game.isRunning) {
            this.audioManager.playPause();
            this.game.stop();
            this.startBtn.disabled = false;
            this.pauseBtn.disabled = true;
            this.startBtn.textContent = '▶ 继续';
            this.stopStatsUpdate();
        }
    }

    handleReset() {
        this.audioManager.playReset();
        this.game.reset();
        this.startBtn.disabled = false;
        this.pauseBtn.disabled = true;
        this.startBtn.textContent = '▶ 开始';
        this.updateStatsDisplay();
        this.stopStatsUpdate();
    }

    startStatsUpdate() {
        if (this.statsUpdateInterval) return;
        this.statsUpdateInterval = setInterval(() => {
            this.updateStatsDisplay();
        }, 100);
    }

    stopStatsUpdate() {
        if (this.statsUpdateInterval) {
            clearInterval(this.statsUpdateInterval);
            this.statsUpdateInterval = null;
        }
        this.updateStatsDisplay();
    }

    updateStatsDisplay() {
        const stats = this.game.getStats();
        this.pointCountEl.textContent = stats.pointCount.toLocaleString();
        this.iterationEl.textContent = stats.iteration.toLocaleString();
    }
}

document.addEventListener('DOMContentLoaded', () => {
    new UIController();
});
