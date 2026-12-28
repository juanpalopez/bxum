import { Head, Link } from "@inertiajs/react";
import { useState } from "react";

import type { Event } from "../../types";

const Show = ({ event }: { event: Event }) => {
  const [going, setGoing] = useState(1);
  return (
    <>
      <Head title={event.title} />
      <h1>{event.title}</h1>
      <p>{event.place}</p>
      <button type="button" onClick={() => setGoing((n) => n + 1)}>
        {going} going
      </button>
      <Link href={`/events/${event.id}`} method="delete">
        Delete
      </Link>
    </>
  );
};

export default Show;
