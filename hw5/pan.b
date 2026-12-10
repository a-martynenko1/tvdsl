	switch (t->back) {
	default: Uerror("bad return move");
	case  0: goto R999; /* nothing to undo */

		 /* CLAIM liveness1 */
;
		;
		;
		;
		
	case 5: // STATE 13
		;
		p_restor(II);
		;
		;
		goto R999;

		 /* CLAIM response1 */
;
		;
		;
		;
		
	case 8: // STATE 13
		;
		p_restor(II);
		;
		;
		goto R999;

		 /* CLAIM safety2 */
;
		
	case 9: // STATE 1
		goto R999;

	case 10: // STATE 10
		;
		p_restor(II);
		;
		;
		goto R999;

		 /* CLAIM safety1 */
;
		
	case 11: // STATE 1
		goto R999;

	case 12: // STATE 10
		;
		p_restor(II);
		;
		;
		goto R999;

		 /* PROC env */

	case 13: // STATE 1
		;
		now.loss = trpt->bup.oval;
		;
		goto R999;

	case 14: // STATE 2
		;
		now.loss = trpt->bup.oval;
		;
		goto R999;

	case 15: // STATE 6
		;
		p_restor(II);
		;
		;
		goto R999;

		 /* PROC receiver */
;
		;
		
	case 17: // STATE 2
		;
		now.r = trpt->bup.oval;
		;
		goto R999;

	case 18: // STATE 8
		;
		p_restor(II);
		;
		;
		goto R999;

		 /* PROC channel */
;
		;
		
	case 20: // STATE 2
		;
		now.s = trpt->bup.oval;
		;
		goto R999;

	case 21: // STATE 8
		;
		p_restor(II);
		;
		;
		goto R999;
	}

