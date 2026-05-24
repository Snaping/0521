class TreeAnimation {
    constructor() {
        this.canvas = document.getElementById('treeCanvas');
        this.tree = new PythagorasTree(this.canvas);

        this.depthSlider = document.getElementById('depth');
        this.angleSlider = document.getElementById('angle');
        this.speedSlider = document.getElementById('speed');
        this.baseSizeSlider = document.getElementById('baseSize');

        this.depthValue = document.getElementById('depthValue');
        this.angleValue = document.getElementById('angleValue');
        this.speedValue = document.getElementById('speedValue');
        this.baseSizeValue = document.getElementById('baseSizeValue');

        this.btnGrow = document.getElementById('btnGrow');
        this.btnReplay = document.getElementById('btnReplay');
        this.btnReset = document.getElementById('btnReset');

        this.timerId = null;
        this.drawIndex = 0;

        this.bindEvents();
        this.updateSliderValues();
    }

    bindEvents() {
        this.depthSlider.addEventListener('input', () => this.updateSliderValues());
        this.angleSlider.addEventListener('input', () => this.updateSliderValues());
        this.speedSlider.addEventListener('input', () => this.updateSliderValues());
        this.baseSizeSlider.addEventListener('input', () => this.updateSliderValues());

        this.btnGrow.addEventListener('click', () => this.startGrowth());
        this.btnReplay.addEventListener('click', () => this.replay());
        this.btnReset.addEventListener('click', () => this.reset());
    }

    updateSliderValues() {
        this.depthValue.textContent = this.depthSlider.value;
        this.angleValue.textContent = this.angleSlider.value;
        this.speedValue.textContent = this.speedSlider.value;
        this.baseSizeValue.textContent = this.baseSizeSlider.value;
    }

    startGrowth() {
        if (this.tree.isAnimating) return;

        this.stopTimer();
        this.tree.clear();

        const depth = parseInt(this.depthSlider.value);
        const angle = parseFloat(this.angleSlider.value);
        const baseSize = parseFloat(this.baseSizeSlider.value);

        this.tree.buildTree(depth, baseSize, angle);

        if (this.tree.count() === 0) {
            return;
        }

        this.tree.isAnimating = true;
        this.drawIndex = 0;

        this.animate();
    }

    animate() {
        const speed = parseFloat(this.speedSlider.value);
        const total = this.tree.count();
        const rects = this.tree.allRectangles;

        const batchSize = Math.max(1, Math.floor(speed * 2));
        const delay = Math.max(5, 60 / speed);

        for (let i = 0; i < batchSize && this.drawIndex < total; i++) {
            const r = rects[this.drawIndex];
            this.tree.drawRect(r.x, r.y, r.size, r.angle, r.depth);
            this.drawIndex++;
        }

        if (this.drawIndex < total) {
            this.timerId = setTimeout(() => this.animate(), delay);
        } else {
            this.tree.isAnimating = false;
        }
    }

    replay() {
        this.stopTimer();
        this.tree.isAnimating = false;
        this.startGrowth();
    }

    reset() {
        this.stopTimer();
        this.tree.clear();
        this.tree.isAnimating = false;
        this.drawIndex = 0;
    }

    stopTimer() {
        if (this.timerId) {
            clearTimeout(this.timerId);
            this.timerId = null;
        }
    }
}

window.addEventListener('load', () => {
    new TreeAnimation();
});
