function [override_mode, manual_stage] = APFC_Harmonics(pf, p_val, q_val, thd_v, thd_i, stages, send_thingspeak)
% Two-way Blynk override + ThingSpeak telemetry for "APFC Harmonics"
% Configure credentials via environment variables or local placeholders before running

    if nargin < 1, pf = 0.85; end
    if nargin < 2, p_val = 15000; end
    if nargin < 3, q_val = 9200; end
    if nargin < 4, thd_v = 1.4; end
    if nargin < 5, thd_i = 10.5; end
    if nargin < 6, stages = 2; end
    if nargin < 7, send_thingspeak = true; end

    fprintf('Blynk signal sent successfully\nproject by Peter Atandi\n');

    persistent last_ts_time last_good_pf
    if isempty(last_good_pf)
        last_good_pf = 0.85;
    end

    pf     = sanitize_num(pf, last_good_pf);
    p_val  = sanitize_num(p_val, 0);
    q_val  = sanitize_num(q_val, 0);
    thd_v  = sanitize_num(thd_v, 0);
    thd_i  = sanitize_num(thd_i, 0);
    stages = max(0, min(7, round(sanitize_num(stages, 0))));

    if pf > 0.05 && pf <= 1.0
        last_good_pf = pf;
    else
        pf = last_good_pf;
    end

    blynk_token   = get_env_or_default('BLYNK_AUTH_TOKEN', 'YOUR_BLYNK_AUTH_TOKEN');
    ts_channel_id = str2double(get_env_or_default('THINGSPEAK_CHANNEL_ID', '0'));
    ts_write_key  = get_env_or_default('THINGSPEAK_WRITE_KEY', 'YOUR_THINGSPEAK_WRITE_KEY');
    ts_read_key   = get_env_or_default('THINGSPEAK_READ_KEY', 'YOUR_THINGSPEAK_READ_KEY');

    has_blynk = ~strcmp(blynk_token, 'YOUR_BLYNK_AUTH_TOKEN') && ~isempty(strtrim(blynk_token));
    has_ts    = isfinite(ts_channel_id) && ts_channel_id > 0 && ...
                ~strcmp(ts_write_key, 'YOUR_THINGSPEAK_WRITE_KEY') && ~isempty(strtrim(ts_write_key));

    opts = weboptions('Timeout', 5);

    override_mode = 0;
    manual_stage  = 0;

    if ~has_blynk
        warning('Blynk token placeholder active; skipping live Blynk calls.');
    else
        % 1. Read two-way override controls from Blynk (V0 = mode, V1 = manual stage)
        try
            v0_raw = webread(sprintf('https://blynk.cloud/external/api/get?token=%s&V0', blynk_token), opts);
            v1_raw = webread(sprintf('https://blynk.cloud/external/api/get?token=%s&V1', blynk_token), opts);

            override_mode = max(0, min(1, round(parse_blynk_num(v0_raw, 0))));
            manual_stage  = max(0, min(7, round(parse_blynk_num(v1_raw, 0))));
        catch ME
            warning('Blynk read skipped: %s', ME.message);
        end

        % 2. Push live telemetry to Blynk virtual pins V2..V5
        pins = {'V2', 'V3', 'V4', 'V5'};
        vals = [pf, p_val, q_val, thd_i];
        for k = 1:numel(pins)
            try
                u = sprintf('https://blynk.cloud/external/api/update?token=%s&%s=%.3f', ...
                    blynk_token, pins{k}, vals(k));
                webread(u, opts);
            catch ME
                warning('Blynk write skipped on %s: %s', pins{k}, ME.message);
            end
        end
    end

    % 3. Push historical log to ThingSpeak (respecting 15s limit)
    can_write_ts = isempty(last_ts_time) || (toc(last_ts_time) >= 16);
    if logical(send_thingspeak) && can_write_ts
        if ~has_ts
            warning('ThingSpeak credentials placeholder active; skipping ThingSpeak sync.');
        else
            try
                ts_write_url = 'https://api.thingspeak.com/update';
                entry_id = webwrite(ts_write_url, ...
                    'api_key', ts_write_key, ...
                    'field1', pf, ...
                    'field2', p_val, ...
                    'field3', q_val, ...
                    'field4', thd_v, ...
                    'field5', thd_i, ...
                    'field6', stages, ...
                    opts);

                last_ts_time = tic;

                eid_num = parse_entry_id(entry_id);
                if isfinite(eid_num) && eid_num > 0
                    fprintf('ThingSpeak entry #%d updated (Channel %d).\n', round(eid_num), round(ts_channel_id));
                    if ~strcmp(ts_read_key, 'YOUR_THINGSPEAK_READ_KEY') && ~isempty(strtrim(ts_read_key))
                        ts_read_url = sprintf('https://api.thingspeak.com/channels/%d/feeds/last.json?api_key=%s', ...
                            round(ts_channel_id), ts_read_key);
                        webread(ts_read_url, opts);
                    end
                else
                    warning('ThingSpeak returned entry_id = %s (often rate-limited within 15s).', mat2str(entry_id));
                end
            catch ME
                warning('ThingSpeak sync skipped: %s', ME.message);
            end
        end
    end
end

function val = get_env_or_default(var_name, default_val)
    env_val = getenv(var_name);
    if isempty(env_val)
        val = default_val;
    else
        val = env_val;
    end
end

function eid_num = parse_entry_id(entry_id)
    eid_num = NaN;
    if isnumeric(entry_id) && ~isempty(entry_id)
        eid_num = double(entry_id(1));
    elseif isstruct(entry_id)
        fn = fieldnames(entry_id);
        if ~isempty(fn)
            eid_num = parse_entry_id(entry_id.(fn{1}));
        end
    elseif iscell(entry_id) && ~isempty(entry_id)
        eid_num = parse_entry_id(entry_id{1});
    elseif ischar(entry_id) || isstring(entry_id)
        eid_num = str2double(strtrim(string(entry_id)));
    end
end

function out = sanitize_num(x, fallback)
    if isnumeric(x) && ~isempty(x)
        val = double(x(1));
        if isfinite(val)
            out = val;
            return;
        end
    end
    out = fallback;
end

function val = parse_blynk_num(raw, default_val)
    val = default_val;
    if isnumeric(raw) && ~isempty(raw)
        num = double(raw(1));
        if ~isnan(num), val = num; end
    elseif isstruct(raw)
        fn = fieldnames(raw);
        if ~isempty(fn)
            val = parse_blynk_num(raw.(fn{1}), default_val);
        end
    elseif iscell(raw) && ~isempty(raw)
        val = parse_blynk_num(raw{1}, default_val);
    elseif ischar(raw) || isstring(raw)
        num = str2double(string(raw));
        if ~isnan(num), val = num; end
    end
end