class PythagorasTree {
    constructor(canvas) {
        this.canvas = canvas;
        this.ctx = canvas.getContext('2d');
        this.allRectangles = [];
        this.isAnimating = false;

        const dpr = window.devicePixelRatio || 1;
        this.cssWidth = 900;
        this.cssHeight = 550;
        this.canvas.width = this.cssWidth * dpr;
        this.canvas.height = this.cssHeight * dpr;
        this.ctx.scale(dpr, dpr);
    }

    clear() {
        this.ctx.clearRect(0, 0, this.cssWidth, this.cssHeight);
        this.allRectangles = [];
    }

    drawRect(x, y, size, angleDeg, depth) {
        const angle = (angleDeg * Math.PI) / 180;

        this.ctx.save();
        this.ctx.translate(x, y);
        this.ctx.rotate(angle);

        const hue = 100 + (14 - depth) * 14;
        const sat = 55 + depth * 3;
        const light = 22 + depth * 4;

        this.ctx.fillStyle = `hsla(${hue}, ${sat}%, ${light}%, 0.92)`;
        this.ctx.strokeStyle = `hsla(${hue}, ${sat}%, ${Math.min(light + 18, 65)}%, 0.7)`;
        this.ctx.lineWidth = 1;

        this.ctx.beginPath();
        this.ctx.rect(-size / 2, -size, size, size);
        this.ctx.fill();
        this.ctx.stroke();

        this.ctx.restore();
    }

    computeBranch(x, y, size, angleDeg, direction, branchAngleDeg) {
        const angle = (angleDeg * Math.PI) / 180;
        const branchRad = (branchAngleDeg * Math.PI) / 180;

        const topX = x - Math.sin(angle) * size;
        const topY = y - Math.cos(angle) * size;

        const newSize = size * Math.cos(branchRad);
        const newAngle = direction === 'left' ? angleDeg - branchAngleDeg : angleDeg + branchAngleDeg;

        const newRad = (newAngle * Math.PI) / 180;
        const halfNew = newSize / 2;

        const newX = topX + Math.sin(newRad) * halfNew;
        const newY = topY + Math.cos(newRad) * halfNew;

        return { x: newX, y: newY, size: newSize, angle: newAngle };
    }

    buildTree(depth, baseSize, branchAngleDeg) {
        this.allRectangles = [];

        const startX = this.cssWidth / 2;
        const startY = this.cssHeight - 30;

        this.recurse(startX, startY, baseSize, 0, depth, branchAngleDeg);
        this.allRectangles.sort((a, b) => b.depth - a.depth);
    }

    recurse(x, y, size, angleDeg, depth, branchAngleDeg) {
        if (depth <= 0 || size < 1) return;

        this.allRectangles.push({ x, y, size, angle: angleDeg, depth });

        if (depth > 1) {
            const left = this.computeBranch(x, y, size, angleDeg, 'left', branchAngleDeg);
            this.recurse(left.x, left.y, left.size, left.angle, depth - 1, branchAngleDeg);

            const right = this.computeBranch(x, y, size, angleDeg, 'right', branchAngleDeg);
            this.recurse(right.x, right.y, right.size, right.angle, depth - 1, branchAngleDeg);
        }
    }

    count() {
        return this.allRectangles.length;
    }
}
