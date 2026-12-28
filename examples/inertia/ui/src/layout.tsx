import { Link, usePage } from "@ilha/inertia";
import type { View } from "ilha";

export const Layout = ({ children }: { children?: View }) => {
  const { flash } = usePage();
  return (
    <>
      <nav>
        <Link href="/">Events</Link>
        <Link href="/events/new" prefetch>
          New event
        </Link>
      </nav>
      {flash.message ? <p class="flash">{String(flash.message)}</p> : null}
      <main>{children}</main>
    </>
  );
};
