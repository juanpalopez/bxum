/** What `src/main.blood` sends. */
export interface Event {
  id: number;
  title: string;
  place: string;
}

export interface Stats {
  events: number;
  places: number;
}
