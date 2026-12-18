#pragma once
class AS47Web;
// NOTEBOOK-VIEWS-20261118: -S47NotebookViews, the picture tour of every page of the player's notebook (S47NotebookViews.cpp). Called
// from AS47Web's start beside the other tours; nothing happens without the flag.
void S47BeginNotebookViews(AS47Web* W);
