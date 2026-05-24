class ChaosGame {
    constructor(canvas, audioManager) {
        this.canvas = canvas;
        this.ctx = canvas.getContext('2d');
        this.audioManager = audioManager;

        this.width = canvas.width;
        this.height = canvas.height;
        this.padding = 20;

        this.anchors = [];
        this.currentPoint = null;
        this.pointCount = 0;
        this.iteration = 0;
        this.isRunning = false;
        this.animationId = null;
        this.speed = 5;
        this.pointsPerFrame = 50;
        this.colorTheme = 'neon';
        this.hueBase = 0;

        this.colorThemes = {
            neon: { bg: '#0a0a0f', hue: (i) => (i * 0.3) % 360, sat: 100, light: 60 },
            rainbow: { bg: '#0a0a0f', hue: (i) => (i * 2) % 360, sat: 80, light: 55 },
            mono: { bg: '#0a0a0f', hue: () => 180, sat: 0, light: (i) => 40 + (i % 60) },
            fire: { bg: '#0a0a0f', hue: (i) => (i * 0.5) % 60, sat: 100, light: 55 }
        };

        this.initAnchors();
    }

    initAnchors() {
        const minX = this.padding;
        const maxX = this.width - this.padding;
        const minY = this.padding;
        const maxY = this.height - this.padding;

        const thirdX = (maxX - minX) / 3;
        const thirdY = (maxY - minY) / 3;

        this.anchors = [
            { x: minX, y: minY },
            { x: minX + thirdX, y: minY },
            { x: maxX, y: minY },
            { x: minX, y: minY + thirdY },
            { x: maxX, y: minY + thirdY },
            { x: minX, y: maxY },
            { x: minX + thirdX, y: maxY },
            { x: maxX, y: maxY }
        ];
    }

    setSpeed(speed) {
        this.speed = speed;
        this.pointsPerFrame = speed * 10;
    }

    setColorTheme(theme) {
        this.colorTheme = theme;
    }

    reset() {
        this.stop();
        this.pointCount = 0;
        this.iteration = 0;
        this.hueBase = Math.random() * 360;
        this.clearCanvas();
        this.drawAnchors();
    }

    clearCanvas() {
        const theme = this.colorThemes[this.colorTheme];
        this.ctx.fillStyle = theme.bg;
        this.ctx.fillRect(0, 0, this.width, this.height);
    }

    drawAnchors() {
        this.anchors.forEach((anchor, i) => {
            this.ctx.beginPath();
            this.ctx.arc(anchor.x, anchor.y, 5, 0, Math.PI * 2);
            this.ctx.fillStyle = `hsl(${i * 45}, 100%, 70%)`;
            this.ctx.fill();

            this.ctx.beginPath();
            this.ctx.arc(anchor.x, anchor.y, 10, 0, Math.PI * 2);
            this.ctx.strokeStyle = `hsla(${i * 45}, 100%, 70%, 0.5)`;
            this.ctx.lineWidth = 1;
            this.ctx.stroke();
        });
    }

    getRandomAnchor() {
        return Math.floor(Math.random() * this.anchors.length);
    }

    moveToAnchor(point, anchorIndex) {
        const anchor = this.anchors[anchorIndex];
        return {
            x: point.x + (anchor.x - point.x) * (2 / 3),
            y: point.y + (anchor.y - point.y) * (2 / 3)
        };
    }

    getPointColor(i) {
        const theme = this.colorThemes[this.colorTheme];
        const hue = typeof theme.hue === 'function' ? (theme.hue(i + this.hueBase) % 360) : theme.hue;
        const sat = theme.sat;
        const light = typeof theme.light === 'function' ? theme.light(i) : theme.light;
        return `hsl(${hue}, ${sat}%, ${light}%)`;
    }

    drawPoint(x, y, i) {
        const color = this.getPointColor(i);
        this.ctx.fillStyle = color;
        this.ctx.fillRect(x - 0.5, y - 0.5, 1.5, 1.5);
    }

    start() {
        if (this.isRunning) return;

        if (!this.currentPoint) {
            this.currentPoint = {
                x: Math.random() * (this.width - 2 * this.padding) + this.padding,
                y: Math.random() * (this.height - 2 * this.padding) + this.padding
            };
            this.clearCanvas();
            this.drawAnchors();
        }

        this.isRunning = true;
        this.gameLoop();
    }

    stop() {
        this.isRunning = false;
        if (this.animationId) {
            cancelAnimationFrame(this.animationId);
            this.animationId = null;
        }
    }

    gameLoop() {
        if (!this.isRunning) return;

        for (let i = 0; i < this.pointsPerFrame; i++) {
            const anchorIndex = this.getRandomAnchor();
            this.currentPoint = this.moveToAnchor(this.currentPoint, anchorIndex);
            this.drawPoint(this.currentPoint.x, this.currentPoint.y, this.pointCount);
            this.pointCount++;
            this.iteration++;

            if (this.pointCount % 500 === 0) {
                this.audioManager.playClick();
            }
        }

        this.animationId = requestAnimationFrame(() => this.gameLoop());
    }

    getStats() {
        return {
            pointCount: this.pointCount,
            iteration: this.iteration
        };
    }
}

window.ChaosGame = ChaosGame;
