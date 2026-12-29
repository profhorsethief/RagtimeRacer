# Ragtime Racer: The Missing Songbook — visual test pack
Version v0.5.0, Phase 5D.4A

## Fictional premise
A gust of wind has scattered the pages of Scott Joplin's songbook across the mountains of British Columbia. Join Tux on a downhill adventure through Whistler and Blackcomb. Collect the lost sheet music, master the mountain trails, and race against the clock!

The story is fictional. The course names reference real ski areas and facilities, but the existing game terrain is not a geographically accurate model of those places. The game is independent of the resort, venue, and Olympic organizations.

## Artwork
New title mark, four ragtime-inspired decorative menu corners, an antique gold songbook-page collectible, Canadian flag start/finish gates and marker, corresponding HUD/event icons, and an optional app icon for eventual packaging. Graphics created for this project with image generation; the note markings on the icon/page are decorative and not a transcription of a song. Technical assembly preserves original PNG formats, texture sizes, relative texture names and four-slot atlas order. The original life icon is deliberately untouched. The app icon is a new optional standalone asset and is not installed by the stage script.

Atlas layout (each cell 256x256, left to right): start gate; page; Canadian course marker; finish gate. The three original course item types and their physics are unchanged. The stage script verifies the exact supplied originals before preparing replacements.

## Course display copy
The stage script updates only the 12 title strings and their accompanying descriptions in the open course list. It checks exact original display titles and preserves all other Tcl characters. The course directories, tutorial names, event structure, author credits, item specifications and internal herring tokens are unmodified. If any save/high-score code uses the display names rather than stable course IDs, previously recorded practice-course results may not appear under the new titles; back up the phone's configuration and test on a separate development profile before deployment. No save migration has been attempted.

Reference geography (for naming inspiration only):
- https://www.whistlerblackcomb.com/the-mountain/about-the-mountain/trail-maps.aspx
- https://www.whistlerblackcomb.com/the-mountain/about-the-mountain/terrain-parks.aspx
- https://www.whistlersportlegacies.com/venue-rental/tv-film-locations

## Validation
All replacement textures match the nine original texture dimensions and RGBA channels. The stand-alone app icon is 256x256 RGBA. The course-index transformation was tested on the 165-line course index included in the supplied diagnostic. Tcl parsed both versions; all 12 records, non-display fields, and tutorial event structures matched. The stage script revalidates against the actual local project. No phone hardware test has yet been run on this artwork. The stage contains no new executable or music and does not overwrite the frozen baseline.

The in-game window title, any hardcoded help/tutorial text, credits, pickup sound effects, and final application packaging are separate follow-up work. No protected original music is included in this resource pack.

Public release requires the project's pending license/provenance review; do not treat this private development preview as a distribution approval.
