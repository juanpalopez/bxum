import inertia from "@inertiajs/vite";
import react from "@vitejs/plugin-react";
import { defineConfig } from "vite";

export default defineConfig(({ isSsrBuild }) => ({
  build: {
    // bxum reads the manifest to know the names of the built files.
    manifest: !isSsrBuild,
    outDir: isSsrBuild ? "dist/ssr" : "dist/client",
    rolldownOptions: { input: "src/main.tsx" },
  },
  plugins: [react(), inertia({ ssr: "src/main.tsx" })],
}));
