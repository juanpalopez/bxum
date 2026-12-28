import inertia from "@ilha/inertia/vite";
import { defineConfig } from "vite";

export default defineConfig(({ isSsrBuild }) => ({
  build: {
    // bxum reads the manifest to know the names of the built files.
    manifest: !isSsrBuild,
    outDir: isSsrBuild ? "dist/ssr" : "dist/client",
    rolldownOptions: { input: "src/main.tsx" },
  },
  plugins: [inertia({ ssr: "src/main.tsx" })],
}));
