/** @type {import('tailwindcss').Config} */

export default {
  darkMode: "class",
  content: ["./index.html", "./src/**/*.{js,ts,jsx,tsx}"],
  theme: {
    container: {
      center: true,
    },
    extend: {
      fontFamily: {
        serif: ['"Noto Serif SC"', 'serif'],
        sans: ['"Noto Sans SC"', 'sans-serif'],
      },
      colors: {
        earth: {
          50: '#fbf5ea',
          100: '#f4ecd8',
          200: '#e8d9b5',
          300: '#d4a566',
          400: '#b8884a',
          500: '#8b5a2b',
          600: '#6b4423',
          700: '#4e2f18',
          800: '#3a2b1f',
          900: '#1e1612',
        },
        bronze: '#4b6b5e',
        rust: '#8a3b2b',
      },
      boxShadow: {
        'glow-gold': '0 0 18px rgba(212, 165, 102, 0.55)',
        'inset-soil': 'inset 0 0 40px rgba(0,0,0,0.45)',
      },
      keyframes: {
        dust: {
          '0%': { transform: 'translateY(0) scale(1)', opacity: '0.9' },
          '100%': { transform: 'translateY(-40px) scale(1.6)', opacity: '0' },
        },
        dig: {
          '0%': { transform: 'translateX(0) rotate(0deg)' },
          '50%': { transform: 'translateX(-6px) rotate(-6deg)' },
          '100%': { transform: 'translateX(0) rotate(0deg)' },
        },
        shimmer: {
          '0%, 100%': { opacity: '0.4' },
          '50%': { opacity: '1' },
        },
      },
      animation: {
        dust: 'dust 1.2s ease-out forwards',
        dig: 'dig 0.4s ease-in-out infinite',
        shimmer: 'shimmer 2.4s ease-in-out infinite',
      },
    },
  },
  plugins: [],
};
