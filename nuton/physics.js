// physics.js — Newton's Cradle 物理引擎
// 提供：小球模型、单摆运动、弹性碰撞（动量 & 机械能守恒）

const Physics = (() => {
    class Ball {
        constructor(pivotX, pivotY, length, mass, angle = 0) {
            this.pivotX = pivotX;
            this.pivotY = pivotY;
            this.length = length;
            this.mass = mass;
            this.angle = angle;
            this.angVel = 0;
        }

        get ballX() {
            return this.pivotX + this.length * Math.sin(this.angle);
        }

        get ballY() {
            return this.pivotY + this.length * Math.cos(this.angle);
        }

        get tangentialVelocity() {
            return this.length * this.angVel;
        }

        setTangentialVelocity(v) {
            this.angVel = v / this.length;
        }
    }

    function stepPendulum(ball, dt, gravity, damping) {
        const angAcc = -(gravity / ball.length) * Math.sin(ball.angle);
        ball.angVel += angAcc * dt;
        ball.angVel *= (1 - damping);
        ball.angle += ball.angVel * dt;
    }

    function resolveCollision(b1, b2, restitution) {
        const v1 = b1.tangentialVelocity;
        const v2 = b2.tangentialVelocity;
        const m1 = b1.mass;
        const m2 = b2.mass;
        const e = restitution;

        const relVel = v1 - v2;
        if (relVel <= 0) return false;

        const v1New = ((m1 - e * m2) * v1 + (1 + e) * m2 * v2) / (m1 + m2);
        const v2New = ((1 + e) * m1 * v1 + (m2 - e * m1) * v2) / (m1 + m2);

        b1.setTangentialVelocity(v1New);
        b2.setTangentialVelocity(v2New);
        return true;
    }

    function isColliding(b1, b2, radius) {
        const dx = b2.ballX - b1.ballX;
        const dy = b2.ballY - b1.ballY;
        const dist = Math.sqrt(dx * dx + dy * dy);
        return dist <= 2 * radius + 0.5;
    }

    function totalKinetic(balls) {
        return balls.reduce((sum, b) => {
            const v = b.tangentialVelocity;
            return sum + 0.5 * b.mass * v * v;
        }, 0);
    }

    function totalPotential(balls, gravity) {
        return balls.reduce((sum, b) => {
            const h = b.length * (1 - Math.cos(b.angle));
            return sum + b.mass * gravity * h;
        }, 0);
    }

    function totalMomentum(balls) {
        return balls.reduce((sum, b) => {
            const vx = b.tangentialVelocity * Math.cos(b.angle);
            return sum + b.mass * vx;
        }, 0);
    }

    return {
        Ball,
        stepPendulum,
        resolveCollision,
        isColliding,
        totalKinetic,
        totalPotential,
        totalMomentum,
    };
})();
