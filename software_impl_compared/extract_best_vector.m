function vec = extract_best_vector(gbest)
    % Handles all algorithm return types uniformly

    if isnumeric(gbest)
        vec = gbest(:);

    elseif isstruct(gbest)
        % Yarpiz DE, GA, some SCA return a struct
        if isfield(gbest, 'Position')
            vec = gbest.Position(:);
        elseif isfield(gbest, 'Lbest')
            vec = gbest.Lbest(:);   % For GSA
        else
            error('Unknown struct format for gbest');
        end

    else
        error('Unsupported gbest format');
    end
end
