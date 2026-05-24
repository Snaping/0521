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
        sandstone: "#c9a46b",
        stoneDark: "#1e1814",
        terracotta: "#a03822",
        moonSilver: "#d9d3c7",
        nightBlue: "#0f1a28",
        bronze: "#6b5842",
      },
      fontFamily: {
        display: ['Cinzel', 'serif'],
        serif: ['Lora', 'Georgia', 'serif'],
      },
    },
  },
  plugins: [],
};
