import { Head, Link } from "@ilha/inertia";
import { atom } from "ilha";

import type { Event } from "../../types";

const Show = ({ event }: { event: Event }) => {
  const going = atom(1);
  return (
    <>
      <Head title={event.title} />
      <h1>{event.title}</h1>
      <p>{event.place}</p>
      <button type="button" onclick={() => going.update((n) => n + 1)}>
        {going} going
      </button>
      <Link href={`/events/${event.id}`} method="delete">
        Delete
      </Link>
    </>
  );
};

export default Show;
