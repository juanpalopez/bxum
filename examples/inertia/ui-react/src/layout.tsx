import { Link, usePage } from "@inertiajs/react";
import type { ReactNode } from "react";

export const Layout = ({ children }: { children?: ReactNode }) => {
  const { flash } = usePage();
  return (
    <>
      <nav>
        <Link href="/">Events</Link>
        <Link href="/events/new" prefetch>
          New event
        </Link>
      </nav>
      {flash.message ? <p className="flash">{String(flash.message)}</p> : null}
      <main>{children}</main>
    </>
  );
};
