import { Deferred, Head, Link } from "@inertiajs/react";

import type { Event, Stats } from "../../types";

const Index = ({ events, stats }: { events: Event[]; stats?: Stats }) => (
  <>
    <Head title="All" />
    <h1>Events</h1>
    <ul>
      {events.map((event) => (
        <li key={event.id}>
          <Link href={`/events/${event.id}`}>{event.title}</Link> <small>{event.place}</small>
        </li>
      ))}
    </ul>
    <Deferred data="stats" fallback={<p className="stats">Counting...</p>}>
      {() => (
        <p className="stats">
          {stats?.events} events in {stats?.places} places
        </p>
      )}
    </Deferred>
  </>
);

export default Index;
