import { createInertiaApp } from "@inertiajs/react";

import "./app.css";
import { Layout } from "./layout";

// Runs in the browser, and on the server when bxum has pages rendered there.
createInertiaApp({
  layout: () => Layout,
  pages: "./pages",
  title: (title: string) => (title ? `${title} - Events` : "Events"),
});
