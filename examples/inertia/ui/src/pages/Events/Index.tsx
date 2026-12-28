import { Deferred, Head, Link } from "@ilha/inertia";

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
    <Deferred data="stats" fallback={<p class="stats">Counting...</p>}>
      {() => (
        <p class="stats">
          {stats?.events} events in {stats?.places} places
        </p>
      )}
    </Deferred>
  </>
);

export default Index;
