# Party buff icons

**Why:** in a party the owner wants to see at a glance which buffs each member has, as in other MU clients.

## Behaviour
- Small buff icons to the left of each row of the party list, ordered left to right, right-aligned against the row.
- Same artwork as the player's own buff row. Buffs only, no debuffs. At most 5 per member.
- Stronger versions of a buff replace the weaker one, as in the own buff row.
- Hovering an icon shows the buff's name.
- Every member row is treated alike, the player's own included. Members out of sight show no icons.

## Non-goals
- No server change, so no icons for members who are out of sight.
- No debuffs, no remaining time.

## Approaches
- **Client only, reuse the own buff row's art and filtering (chosen):** the client already receives the effects
  other characters have.
- Server sends party members' effects: also covers far-away members, but changes the protocol in both repositories.
- Borrow from another project: the upstream client only tints the row for the defence buff; nothing else usable.
