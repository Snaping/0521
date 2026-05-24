// app.js — Newton's Cradle 主程序
// 负责渲染、用户交互、动画循环

(function () {
    const canvas = document.getElementById('cradleCanvas');
    const ctx = canvas.getContext('2d');

    const BALL_RADIUS = 22;
    const STRING_LENGTH = 200;
    const BALL_MASS = 1;
    const PIVOT_Y = 60;
    const CENTER_X = canvas.width / 2;
    const GRAVITY_SCALE = 100;

    let balls = [];
    let config = {
        ballCount: 5,
        liftAngle: 30,
        gravity: 9.8,
        restitution: 0.98,
        damping: 0.002,
    };

    let running = false;
    let dragIndex = -1;
    let collisionCount = 0;

    function initBalls() {
        balls = [];
        const totalWidth = (config.ballCount - 1) * (BALL_RADIUS * 2);
        const startX = CENTER_X - totalWidth / 2;

        for (let i = 0; i < config.ballCount; i++) {
            const pivotX = startX + i * BALL_RADIUS * 2;
            const angle = i === 0 ? -config.liftAngle * Math.PI / 180 : 0;
            balls.push(new Physics.Ball(pivotX, PIVOT_Y, STRING_LENGTH, BALL_MASS, angle));
        }
        collisionCount = 0;
    }

    function drawFrame() {
        ctx.strokeStyle = '#3a5a6a';
        ctx.lineWidth = 6;
        ctx.beginPath();
        const totalWidth = (config.ballCount - 1) * (BALL_RADIUS * 2);
        const frameLeft = CENTER_X - totalWidth / 2 - 60;
        const frameRight = CENTER_X + totalWidth / 2 + 60;
        const frameTop = 30;
        ctx.moveTo(frameLeft, canvas.height - 40);
        ctx.lineTo(frameLeft, frameTop);
        ctx.lineTo(frameRight, frameTop);
        ctx.lineTo(frameRight, canvas.height - 40);
        ctx.moveTo(frameLeft - 30, canvas.height - 40);
        ctx.lineTo(frameRight + 30, canvas.height - 40);
        ctx.stroke();

        ctx.strokeStyle = '#4ecdc4';
        ctx.lineWidth = 4;
        ctx.beginPath();
        ctx.moveTo(frameLeft, frameTop);
        ctx.lineTo(frameRight, frameTop);
        ctx.stroke();
    }

    function drawBall(ball) {
        ctx.strokeStyle = 'rgba(255, 255, 255, 0.4)';
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.moveTo(ball.pivotX, ball.pivotY);
        ctx.lineTo(ball.ballX, ball.ballY);
        ctx.stroke();

        const grad = ctx.createRadialGradient(
            ball.ballX - 6, ball.ballY - 6, 2,
            ball.ballX, ball.ballY, BALL_RADIUS
        );
        grad.addColorStop(0, '#f0f0f0');
        grad.addColorStop(0.4, '#b0b0b0');
        grad.addColorStop(0.8, '#606060');
        grad.addColorStop(1, '#303030');
        ctx.fillStyle = grad;
        ctx.beginPath();
        ctx.arc(ball.ballX, ball.ballY, BALL_RADIUS, 0, Math.PI * 2);
        ctx.fill();

        ctx.fillStyle = 'rgba(255, 255, 255, 0.6)';
        ctx.beginPath();
        ctx.arc(ball.ballX - 6, ball.ballY - 6, 5, 0, Math.PI * 2);
        ctx.fill();
    }

    function render() {
        ctx.clearRect(0, 0, canvas.width, canvas.height);
        drawFrame();

        for (let i = balls.length - 1; i >= 0; i--) {
            drawBall(balls[i]);
        }
    }

    function update(dt) {
        for (let i = 0; i < balls.length; i++) {
            if (i === dragIndex) continue;
            Physics.stepPendulum(balls[i], dt, config.gravity * GRAVITY_SCALE, config.damping);
        }

        for (let i = 0; i < balls.length - 1; i++) {
            if (Physics.isColliding(balls[i], balls[i + 1], BALL_RADIUS)) {
                if (Physics.resolveCollision(balls[i], balls[i + 1], config.restitution)) {
                    collisionCount++;
                }
            }
        }

        updateDataPanel();
    }

    function updateDataPanel() {
        const ek = Physics.totalKinetic(balls);
        const ep = Physics.totalPotential(balls, config.gravity * GRAVITY_SCALE);
        const p = Physics.totalMomentum(balls);

        document.getElementById('dataEk').textContent = ek.toFixed(3) + ' J';
        document.getElementById('dataEp').textContent = ep.toFixed(3) + ' J';
        document.getElementById('dataE').textContent = (ek + ep).toFixed(3) + ' J';
        document.getElementById('dataP').textContent = p.toFixed(3) + ' kg·m/s';
        document.getElementById('dataC').textContent = collisionCount;
    }

    let lastTime = 0;
    function loop(time) {
        const dt = Math.min((time - lastTime) / 1000, 0.05);
        lastTime = time;

        if (running && dragIndex === -1) {
            const subSteps = 4;
            const subDt = dt / subSteps;
            for (let i = 0; i < subSteps; i++) {
                update(subDt);
            }
        } else {
            updateDataPanel();
        }

        render();
        requestAnimationFrame(loop);
    }

    function getMousePos(e) {
        const rect = canvas.getBoundingClientRect();
        const scaleX = canvas.width / rect.width;
        const scaleY = canvas.height / rect.height;
        const clientX = e.touches ? e.touches[0].clientX : e.clientX;
        const clientY = e.touches ? e.touches[0].clientY : e.clientY;
        return {
            x: (clientX - rect.left) * scaleX,
            y: (clientY - rect.top) * scaleY,
        };
    }

    function hitTest(pos) {
        for (let i = 0; i < balls.length; i++) {
            const b = balls[i];
            const dx = pos.x - b.ballX;
            const dy = pos.y - b.ballY;
            if (dx * dx + dy * dy <= (BALL_RADIUS + 8) ** 2) {
                return i;
            }
        }
        return -1;
    }

    function onPointerDown(e) {
        e.preventDefault();
        const pos = getMousePos(e);
        const idx = hitTest(pos);
        if (idx !== -1) {
            dragIndex = idx;
            running = false;
            document.getElementById('hint').textContent = '拖动中…松开鼠标释放';
        }
    }

    function onPointerMove(e) {
        if (dragIndex === -1) return;
        e.preventDefault();
        const pos = getMousePos(e);
        const ball = balls[dragIndex];
        const dx = pos.x - ball.pivotX;
        const dy = pos.y - ball.pivotY;
        let angle = Math.atan2(dx, dy);
        const maxAngle = 80 * Math.PI / 180;
        angle = Math.max(-maxAngle, Math.min(maxAngle, angle));
        ball.angle = angle;
        ball.angVel = 0;
        render();
        updateDataPanel();
    }

    function onPointerUp() {
        if (dragIndex !== -1) {
            dragIndex = -1;
            running = true;
            document.getElementById('hint').textContent = '点击并拖动左侧小球，或使用下方滑块设置角度';
        }
    }

    function bindSlider(id, valId, key, formatter) {
        const slider = document.getElementById(id);
        const valEl = document.getElementById(valId);
        slider.addEventListener('input', () => {
            const v = parseFloat(slider.value);
            config[key] = v;
            valEl.textContent = formatter(v);
        });
    }

    bindSlider('ballCount', 'ballCountVal', 'ballCount', v => v);
    bindSlider('liftAngle', 'liftAngleVal', 'liftAngle', v => v + '°');
    bindSlider('gravity', 'gravityVal', 'gravity', v => v.toFixed(1) + ' m/s²');
    bindSlider('restitution', 'restitutionVal', 'restitution', v => parseFloat(v).toFixed(2));
    bindSlider('damping', 'dampingVal', 'damping', v => parseFloat(v).toFixed(3));

    document.getElementById('ballCount').addEventListener('change', () => {
        initBalls();
        collisionCount = 0;
        running = false;
    });

    document.getElementById('liftAngle').addEventListener('change', () => {
        balls[0].angle = -config.liftAngle * Math.PI / 180;
        balls[0].angVel = 0;
        for (let i = 1; i < balls.length; i++) {
            balls[i].angle = 0;
            balls[i].angVel = 0;
        }
        running = false;
    });

    document.getElementById('btnStart').addEventListener('click', () => {
        running = true;
    });

    document.getElementById('btnPause').addEventListener('click', () => {
        running = false;
    });

    document.getElementById('btnReset').addEventListener('click', () => {
        initBalls();
        running = false;
    });

    canvas.addEventListener('mousedown', onPointerDown);
    canvas.addEventListener('mousemove', onPointerMove);
    canvas.addEventListener('mouseup', onPointerUp);
    canvas.addEventListener('mouseleave', onPointerUp);
    canvas.addEventListener('touchstart', onPointerDown, { passive: false });
    canvas.addEventListener('touchmove', onPointerMove, { passive: false });
    canvas.addEventListener('touchend', onPointerUp);

    initBalls();
    updateDataPanel();
    requestAnimationFrame(loop);
})();
