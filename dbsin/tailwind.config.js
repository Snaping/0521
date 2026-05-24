/** @type {import('tailwindcss').Config} */

export default {
  darkMode: "class",
  content: ["./index.html", "./src/**/*.{js,ts,jsx,tsx}"],
  theme: {
    container: {
      center: true,
    },
    extend: {
      colors: {
        abyssal: {
          900: "#050a14",
          800: "#0b1724",
          700: "#102335",
          600: "#1a3350",
        },
        glow: {
          cyan: "#00e5ff",
          red: "#ff4d4f",
          yellow: "#ffb547",
          green: "#10e0a0",
        },
      },
      fontFamily: {
        mono: ['"JetBrains Mono"', '"Fira Code"', "Consolas", "monospace"],
        display: ['"Orbitron"', '"JetBrains Mono"', "system-ui", "sans-serif"],
      },
      boxShadow: {
        glowcyan: "0 0 18px rgba(0,229,255,0.45)",
        glowred: "0 0 20px rgba(255,77,79,0.55)",
      },
      keyframes: {
        pulseRing: {
          "0%": { transform: "scale(0.6)", opacity: "0.9" },
          "100%": { transform: "scale(2.4)", opacity: "0" },
        },
        breath: {
          "0%,100%": { opacity: "0.6" },
          "50%": { opacity: "1" },
        },
      },
      animation: {
        pulseRing: "pulseRing 2.2s ease-out infinite",
        breath: "breath 1.6s ease-in-out infinite",
      },
    },
  },
  plugins: [],
};
