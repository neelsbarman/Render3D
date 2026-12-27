import react from '@vitejs/plugin-react'
import { defineConfig } from 'vitest/config'

export default defineConfig({
  plugins: [react()],
  server: {
    port: 5173,
    strictPort: true,
    // The browser only talks to this server, so the backend does not need CORS.
    proxy: { '/api': 'http://localhost:5080' },
  },
  preview: {
    port: 5173,
    proxy: { '/api': 'http://localhost:5080' },
  },
  build: {
    rolldownOptions: {
      output: {
        // The chart library is large and changes rarely, so it gets its own file.
        codeSplitting: { groups: [{ name: 'charts', test: /node_modules[\\/](recharts|d3-)/ }] },
      },
    },
  },
  test: {
    environment: 'jsdom',
    setupFiles: './src/setupTests.ts',
  },
})
